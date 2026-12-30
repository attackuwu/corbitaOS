#include "virtio.h"
#include "pmm.h"
#include "vmm.h"

static VIRTIO_DEV g_vdevs[VIRTIO_MAX_DEVS];
static size_t g_vdev_count;

const char *virtio_device_name(uint16_t device_id)
{
    switch (device_id) {
    case VIRTIO_DEV_NET_LEGACY: return "virtio-net (legacy)";
    case VIRTIO_DEV_BLK_LEGACY: return "virtio-blk (legacy)";
    case VIRTIO_DEV_NET_MODERN: return "virtio-net (modern 1.0)";
    case VIRTIO_DEV_BLK_MODERN: return "virtio-blk (modern 1.0)";
    case VIRTIO_DEV_GPU_MODERN: return "virtio-gpu (modern 1.0)";
    default:                    return "virtio-other";
    }
}

/*
 * MMIO-области выше первого 4 ГиБ не попадают в тождественное окно VMM.
 * Отображаем их в отдельный высокий слот (PML4[256]), не пересекающийся
 * с пользовательским пространством (USER_CODE_BASE живёт в PML4[1]).
 */
#define VIRTIO_MMIO_ALIAS_BASE   0xFFFF800000000000ULL
#define VIRTIO_MMIO_BAR_STRIDE   0x10000000ULL

static volatile uint8_t *virtio_bar_pointer(const PCI_DEVICE *p, uint8_t bar_idx,
                                            uint32_t offset, uint32_t length)
{
    uint64_t bar_phys = p->bar[bar_idx] & ~0xFFFULL;
    uint64_t region = p->bar[bar_idx] + offset;

    if (region + length <= 0x100000000ULL) {
        return (volatile uint8_t *)(uintptr_t)region;
    }

    uint64_t alias = VIRTIO_MMIO_ALIAS_BASE +
                     (uint64_t)bar_idx * VIRTIO_MMIO_BAR_STRIDE;
    uint64_t start = region & ~0xFFFULL;
    uint64_t end = (region + (uint64_t)(length ? length : 1u) + 0xFFFULL) & ~0xFFFULL;
    uint64_t page;

    for (page = start; page < end; page += 0x1000ULL) {
        uint64_t virt = alias + (page - bar_phys);
        vmm_map_page(virt, page, VMM_KERNEL_FLAGS | VMM_PCD | VMM_PWT);
    }
    return (volatile uint8_t *)(uintptr_t)(alias + (region - bar_phys));
}

static void virtio_parse_caps(VIRTIO_DEV *vdev)
{
    const PCI_DEVICE *p = vdev->pci;
    uint8_t ptr = p->cap_ptr;
    unsigned int guard = 48u;

    while (ptr != 0u && guard-- > 0u) {
        uint8_t cap_id = pci_read_u8(p->bus, p->slot, p->func, ptr);
        uint8_t next = (uint8_t)(pci_read_u8(p->bus, p->slot, p->func, (uint8_t)(ptr + 1u)) & 0xFCu);

        if (cap_id == 0x09u) {
            uint8_t cfg_type = pci_read_u8(p->bus, p->slot, p->func, (uint8_t)(ptr + 3u));
            uint8_t bar_idx  = pci_read_u8(p->bus, p->slot, p->func, (uint8_t)(ptr + 4u));
            uint32_t offset  = pci_read_u32(p->bus, p->slot, p->func, (uint8_t)(ptr + 8u));
            uint32_t length  = pci_read_u32(p->bus, p->slot, p->func, (uint8_t)(ptr + 12u));
            if (bar_idx < 6u && !p->bar_is_io[bar_idx] && p->bar[bar_idx] != 0ULL) {
                volatile uint8_t *addr = virtio_bar_pointer(p, bar_idx, offset, length);
                if (cfg_type == VIRTIO_PCI_CAP_COMMON_CFG) {
                    vdev->common = (volatile VIRTIO_PCI_COMMON_CFG *)addr;
                } else if (cfg_type == VIRTIO_PCI_CAP_NOTIFY_CFG) {
                    vdev->notify_base = addr;
                    vdev->notify_off_mul = pci_read_u32(p->bus, p->slot, p->func, (uint8_t)(ptr + 16u));
                } else if (cfg_type == VIRTIO_PCI_CAP_ISR_CFG) {
                    vdev->isr = addr;
                } else if (cfg_type == VIRTIO_PCI_CAP_DEVICE_CFG) {
                    vdev->device_cfg = addr;
                }
            }
        }
        ptr = next;
    }

    if (vdev->common != NULL && vdev->notify_base != NULL) {
        vdev->is_modern = 1;
    }
}

void virtio_init(void)
{
    size_t i;
    size_t total = pci_device_count();

    g_vdev_count = 0u;
    for (i = 0u; i < total && g_vdev_count < VIRTIO_MAX_DEVS; ++i) {
        const PCI_DEVICE *p = pci_get_device(i);
        VIRTIO_DEV *v;
        if (p->vendor_id != PCI_VENDOR_VIRTIO) {
            continue;
        }
        v = &g_vdevs[g_vdev_count++];
        v->pci = p;
        v->is_modern = 0;
        v->common = NULL;
        v->notify_base = NULL;
        v->notify_off_mul = 0u;
        v->isr = NULL;
        v->device_cfg = NULL;
        pci_enable_device(p);
        virtio_parse_caps(v);
    }
}

size_t virtio_device_count(void)
{
    return g_vdev_count;
}

VIRTIO_DEV *virtio_get_device(size_t index)
{
    if (index >= g_vdev_count) {
        return NULL;
    }
    return &g_vdevs[index];
}

int virtio_negotiate_modern(VIRTIO_DEV *vdev, uint32_t req_features_hi)
{
    volatile VIRTIO_PCI_COMMON_CFG *c;

    if (vdev == NULL || !vdev->is_modern || vdev->common == NULL) {
        return -1;
    }
    c = vdev->common;

    /* 1. Сброс */
    c->device_status = 0u;
    /* 2. Acknowledge + Driver */
    c->device_status = VIRTIO_STATUS_ACKNOWLEDGE;
    c->device_status = (uint8_t)(VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER);

    /* 3. Согласование возможностей: запрос VIRTIO_F_VERSION_1 (бит 32 -> старший бит 0) */
    c->driver_feature_select = 0u;
    c->driver_feature = 0u;
    c->driver_feature_select = 1u;
    c->driver_feature = req_features_hi | 1u;

    /* 4. FEATURES_OK */
    c->device_status = (uint8_t)(VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER | VIRTIO_STATUS_FEATURES_OK);
    if ((c->device_status & VIRTIO_STATUS_FEATURES_OK) == 0u) {
        c->device_status = VIRTIO_STATUS_FAILED;
        return -2;
    }
    return 0;
}

static void zero_page(uint64_t phys)
{
    uint8_t *p = (uint8_t *)(uintptr_t)phys;
    size_t i;
    for (i = 0u; i < PMM_FRAME_SIZE; ++i) {
        p[i] = 0u;
    }
}

int virtio_setup_split_queue(VIRTIO_DEV *vdev, uint16_t qidx, VIRTQ_SPLIT *vq)
{
    volatile VIRTIO_PCI_COMMON_CFG *c;
    uint16_t qsz;
    uint64_t desc_phys;
    uint64_t used_phys;

    if (vdev == NULL || !vdev->is_modern || vq == NULL) {
        return -1;
    }
    c = vdev->common;
    c->queue_select = qidx;
    qsz = c->queue_size;
    if (qsz == 0u) {
        return -2;
    }
    if (qsz > 64u) {
        qsz = 64u;
        c->queue_size = qsz;
    }

    /* Страница 1: таблица desc (64 * 16 = 1024 Б) + кольцо avail (6 + 128 = 134 Б) */
    desc_phys = pmm_alloc_frame();
    used_phys = pmm_alloc_frame();
    if (desc_phys == 0ULL || used_phys == 0ULL) {
        return -3;
    }
    zero_page(desc_phys);
    zero_page(used_phys);

    vq->size = qsz;
    vq->last_used_idx = 0u;
    vq->desc = (VRING_DESC *)(uintptr_t)desc_phys;
    vq->avail = (VRING_AVAIL *)(uintptr_t)(desc_phys + 2048ULL);
    vq->used = (VRING_USED *)(uintptr_t)used_phys;
    vq->notify_off = c->queue_notify_off;

    c->queue_desc = (uint64_t)(uintptr_t)vq->desc;
    c->queue_avail = (uint64_t)(uintptr_t)vq->avail;
    c->queue_used = (uint64_t)(uintptr_t)vq->used;
    c->queue_enable = 1u;
    return 0;
}

void virtio_notify_queue(VIRTIO_DEV *vdev, uint16_t qidx, const VIRTQ_SPLIT *vq)
{
    volatile uint16_t *doorbell = (volatile uint16_t *)(
        vdev->notify_base + (size_t)vq->notify_off * (size_t)vdev->notify_off_mul);
    *doorbell = qidx;
}
