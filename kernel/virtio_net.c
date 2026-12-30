#include "virtio_net.h"
#include "pmm.h"
#include "virtio.h"

#define RX_SLOT_SIZE 2048u

static VIRTIO_DEV *g_net_dev;
static VIRTQ_SPLIT g_rx_vq;
static VIRTQ_SPLIT g_tx_vq;
static int g_net_ready;
static uint8_t g_mac[6];

static uint8_t *g_rx_bufs[VIRTIO_NET_RX_BUFS];
static VIRTIO_NET_HDR g_tx_hdr __attribute__((aligned(16)));
static uint8_t g_tx_buf[VIRTIO_NET_MAX_FRAME] __attribute__((aligned(16)));

static void vnet_post_rx(uint16_t idx)
{
    uint16_t slot;

    g_rx_vq.desc[idx].addr  = (uint64_t)(uintptr_t)g_rx_bufs[idx];
    g_rx_vq.desc[idx].len   = RX_SLOT_SIZE;
    g_rx_vq.desc[idx].flags = VRING_DESC_F_WRITE;
    g_rx_vq.desc[idx].next  = 0u;

    slot = (uint16_t)(g_rx_vq.avail->idx % g_rx_vq.size);
    g_rx_vq.avail->ring[slot] = idx;
    __asm__ volatile("" ::: "memory");
    g_rx_vq.avail->idx = (uint16_t)(g_rx_vq.avail->idx + 1u);
}

int virtio_net_init(void)
{
    size_t i;
    size_t n = virtio_device_count();

    g_net_ready = 0;
    g_net_dev = NULL;
    for (i = 0u; i < 6u; ++i) {
        g_mac[i] = 0u;
    }

    for (i = 0u; i < n; ++i) {
        VIRTIO_DEV *v = virtio_get_device(i);
        uint16_t k;
        if (v == NULL || !v->is_modern || v->pci->device_id != VIRTIO_DEV_NET_MODERN) {
            continue;
        }
        /* Запрос VIRTIO_NET_F_MAC (бит 5 младший) + VIRTIO_F_VERSION_1 (бит 0 старший) */
        if (virtio_negotiate_modern(v, 0u) != 0) {
            continue;
        }
        if (virtio_setup_split_queue(v, 0u, &g_rx_vq) != 0) {
            continue;
        }
        if (virtio_setup_split_queue(v, 1u, &g_tx_vq) != 0) {
            continue;
        }

        /* Выделяем 8 * 2048 Б = 16 КиБ (4 кадра) под RX-кольцо */
        for (k = 0u; k < VIRTIO_NET_RX_BUFS; k = (uint16_t)(k + 2u)) {
            uint64_t page = pmm_alloc_frame();
            if (page == 0ULL) {
                break;
            }
            g_rx_bufs[k]      = (uint8_t *)(uintptr_t)page;
            g_rx_bufs[k + 1u] = (uint8_t *)(uintptr_t)(page + RX_SLOT_SIZE);
        }
        if (k < VIRTIO_NET_RX_BUFS) {
            continue;
        }

        if (v->device_cfg != NULL) {
            for (k = 0u; k < 6u; ++k) {
                g_mac[k] = v->device_cfg[k];
            }
        }

        v->common->device_status = (uint8_t)(
            VIRTIO_STATUS_ACKNOWLEDGE |
            VIRTIO_STATUS_DRIVER |
            VIRTIO_STATUS_FEATURES_OK |
            VIRTIO_STATUS_DRIVER_OK);

        for (k = 0u; k < VIRTIO_NET_RX_BUFS; ++k) {
            vnet_post_rx(k);
        }
        __asm__ volatile("" ::: "memory");
        virtio_notify_queue(v, 0u, &g_rx_vq);

        g_net_dev = v;
        g_net_ready = 1;
        return 1;
    }
    return 0;
}

int virtio_net_ready(void)
{
    return g_net_ready;
}

void virtio_net_get_mac(uint8_t out[6])
{
    size_t i;
    for (i = 0u; i < 6u; ++i) {
        out[i] = g_mac[i];
    }
}

int virtio_net_send(const void *frame, uint16_t len)
{
    const uint8_t *src = (const uint8_t *)frame;
    uint16_t slot;
    uint32_t timeout = 2000000u;
    size_t i;

    if (!g_net_ready || g_net_dev == NULL || frame == NULL || len == 0u || len > VIRTIO_NET_MAX_FRAME) {
        return -1;
    }

    g_tx_hdr.flags = 0u;
    g_tx_hdr.gso_type = 0u;
    g_tx_hdr.hdr_len = 0u;
    g_tx_hdr.gso_size = 0u;
    g_tx_hdr.csum_start = 0u;
    g_tx_hdr.csum_offset = 0u;
    g_tx_hdr.num_buffers = 0u;

    for (i = 0u; i < (size_t)len; ++i) {
        g_tx_buf[i] = src[i];
    }

    /* Цепочка TX из 2 дескрипторов: [0]=virtio_net_hdr -> [1]=кадр Ethernet */
    g_tx_vq.desc[0].addr  = (uint64_t)(uintptr_t)&g_tx_hdr;
    g_tx_vq.desc[0].len   = VIRTIO_NET_HDR_SIZE;
    g_tx_vq.desc[0].flags = VRING_DESC_F_NEXT;
    g_tx_vq.desc[0].next  = 1u;

    g_tx_vq.desc[1].addr  = (uint64_t)(uintptr_t)g_tx_buf;
    g_tx_vq.desc[1].len   = (uint32_t)len;
    g_tx_vq.desc[1].flags = 0u;
    g_tx_vq.desc[1].next  = 0u;

    slot = (uint16_t)(g_tx_vq.avail->idx % g_tx_vq.size);
    g_tx_vq.avail->ring[slot] = 0u;
    __asm__ volatile("" ::: "memory");
    g_tx_vq.avail->idx = (uint16_t)(g_tx_vq.avail->idx + 1u);
    __asm__ volatile("" ::: "memory");

    virtio_notify_queue(g_net_dev, 1u, &g_tx_vq);

    while (g_tx_vq.used->idx == g_tx_vq.last_used_idx && timeout-- > 0u) {
        __asm__ volatile("pause");
    }
    if (g_tx_vq.used->idx == g_tx_vq.last_used_idx) {
        return -2;
    }
    g_tx_vq.last_used_idx = g_tx_vq.used->idx;
    return (int)len;
}

int virtio_net_recv(void *buf, uint16_t max_len)
{
    uint16_t used_slot;
    uint16_t desc_idx;
    uint32_t total_len;
    uint16_t payload_len;
    uint8_t *dst = (uint8_t *)buf;
    size_t i;

    if (!g_net_ready || g_net_dev == NULL || buf == NULL) {
        return -1;
    }
    if (g_rx_vq.used->idx == g_rx_vq.last_used_idx) {
        return 0;
    }

    used_slot = (uint16_t)(g_rx_vq.last_used_idx % g_rx_vq.size);
    desc_idx = (uint16_t)g_rx_vq.used->ring[used_slot].id;
    total_len = g_rx_vq.used->ring[used_slot].len;
    g_rx_vq.last_used_idx = (uint16_t)(g_rx_vq.last_used_idx + 1u);

    payload_len = 0u;
    if (desc_idx < VIRTIO_NET_RX_BUFS && total_len > VIRTIO_NET_HDR_SIZE) {
        uint32_t raw = total_len - VIRTIO_NET_HDR_SIZE;
        payload_len = (raw > (uint32_t)max_len) ? max_len : (uint16_t)raw;
        for (i = 0u; i < (size_t)payload_len; ++i) {
            dst[i] = g_rx_bufs[desc_idx][VIRTIO_NET_HDR_SIZE + i];
        }
    }

    if (desc_idx < VIRTIO_NET_RX_BUFS) {
        vnet_post_rx(desc_idx);
        __asm__ volatile("" ::: "memory");
        virtio_notify_queue(g_net_dev, 0u, &g_rx_vq);
    }
    return (int)payload_len;
}
