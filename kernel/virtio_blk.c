#include "virtio_blk.h"
#include "virtio.h"

static VIRTIO_DEV *g_blk_dev;
static VIRTQ_SPLIT g_blk_vq;
static int g_blk_ready;
static uint64_t g_blk_capacity;

static VIRTIO_BLK_REQ g_req __attribute__((aligned(16)));
static uint8_t g_data_buf[512] __attribute__((aligned(16)));
static volatile uint8_t g_status __attribute__((aligned(16)));

int virtio_blk_init(void)
{
    size_t i;
    size_t n = virtio_device_count();

    g_blk_ready = 0;
    g_blk_dev = NULL;
    g_blk_capacity = 0ULL;

    for (i = 0u; i < n; ++i) {
        VIRTIO_DEV *v = virtio_get_device(i);
        if (v != NULL && v->is_modern && v->pci->device_id == VIRTIO_DEV_BLK_MODERN) {
            if (virtio_negotiate_modern(v, 0u) != 0) {
                continue;
            }
            if (virtio_setup_split_queue(v, 0u, &g_blk_vq) != 0) {
                continue;
            }
            v->common->device_status = (uint8_t)(
                VIRTIO_STATUS_ACKNOWLEDGE |
                VIRTIO_STATUS_DRIVER |
                VIRTIO_STATUS_FEATURES_OK |
                VIRTIO_STATUS_DRIVER_OK);
            if (v->device_cfg != NULL) {
                volatile uint64_t *cap = (volatile uint64_t *)v->device_cfg;
                g_blk_capacity = *cap;
            }
            g_blk_dev = v;
            g_blk_ready = 1;
            return 1;
        }
    }
    return 0;
}

int virtio_blk_ready(void)
{
    return g_blk_ready;
}

uint64_t virtio_blk_capacity(void)
{
    return g_blk_capacity;
}

static int virtio_blk_rw(uint32_t type, uint32_t lba, uint8_t *buf)
{
    uint16_t slot;
    uint32_t timeout = 2000000u;
    size_t i;

    if (!g_blk_ready || g_blk_dev == NULL) {
        return 0;
    }

    g_req.type = type;
    g_req.reserved = 0u;
    g_req.sector = (uint64_t)lba;
    g_status = 0xFFu;

    if (type == VIRTIO_BLK_T_OUT) {
        for (i = 0u; i < 512u; ++i) {
            g_data_buf[i] = buf[i];
        }
    }

    /* Цепочка Split Virtqueue из 3 дескрипторов: [0]=заголовок -> [1]=данные -> [2]=статус */
    g_blk_vq.desc[0].addr  = (uint64_t)(uintptr_t)&g_req;
    g_blk_vq.desc[0].len   = (uint32_t)sizeof(VIRTIO_BLK_REQ);
    g_blk_vq.desc[0].flags = VRING_DESC_F_NEXT;
    g_blk_vq.desc[0].next  = 1u;

    g_blk_vq.desc[1].addr  = (uint64_t)(uintptr_t)g_data_buf;
    g_blk_vq.desc[1].len   = 512u;
    g_blk_vq.desc[1].flags = (uint16_t)(VRING_DESC_F_NEXT | ((type == VIRTIO_BLK_T_IN) ? VRING_DESC_F_WRITE : 0u));
    g_blk_vq.desc[1].next  = 2u;

    g_blk_vq.desc[2].addr  = (uint64_t)(uintptr_t)&g_status;
    g_blk_vq.desc[2].len   = 1u;
    g_blk_vq.desc[2].flags = VRING_DESC_F_WRITE;
    g_blk_vq.desc[2].next  = 0u;

    slot = (uint16_t)(g_blk_vq.avail->idx % g_blk_vq.size);
    g_blk_vq.avail->ring[slot] = 0u;
    __asm__ volatile("" ::: "memory");
    g_blk_vq.avail->idx = (uint16_t)(g_blk_vq.avail->idx + 1u);
    __asm__ volatile("" ::: "memory");

    virtio_notify_queue(g_blk_dev, 0u, &g_blk_vq);

    while (g_blk_vq.used->idx == g_blk_vq.last_used_idx && timeout-- > 0u) {
        __asm__ volatile("pause");
    }
    if (g_blk_vq.used->idx == g_blk_vq.last_used_idx) {
        return 0;
    }
    g_blk_vq.last_used_idx = g_blk_vq.used->idx;

    if (g_status != 0u) {
        return 0;
    }
    if (type == VIRTIO_BLK_T_IN) {
        for (i = 0u; i < 512u; ++i) {
            buf[i] = g_data_buf[i];
        }
    }
    return 1;
}

int virtio_blk_read_sector(uint32_t lba, uint8_t *buf)
{
    return virtio_blk_rw(VIRTIO_BLK_T_IN, lba, buf);
}

int virtio_blk_write_sector(uint32_t lba, const uint8_t *buf)
{
    return virtio_blk_rw(VIRTIO_BLK_T_OUT, lba, (uint8_t *)(uintptr_t)buf);
}
