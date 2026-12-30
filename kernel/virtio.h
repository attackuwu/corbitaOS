#ifndef CORBITA_VIRTIO_H
#define CORBITA_VIRTIO_H

#include <stddef.h>
#include <stdint.h>

#include "pci.h"

/* Значения cfg_type возможностей VirtIO PCI */
#define VIRTIO_PCI_CAP_COMMON_CFG  1u
#define VIRTIO_PCI_CAP_NOTIFY_CFG  2u
#define VIRTIO_PCI_CAP_ISR_CFG     3u
#define VIRTIO_PCI_CAP_DEVICE_CFG  4u

/* Биты состояния устройства VirtIO */
#define VIRTIO_STATUS_ACKNOWLEDGE  1u
#define VIRTIO_STATUS_DRIVER       2u
#define VIRTIO_STATUS_DRIVER_OK    4u
#define VIRTIO_STATUS_FEATURES_OK  8u
#define VIRTIO_STATUS_FAILED       128u

/* Флаги дескриптора Virtqueue */
#define VRING_DESC_F_NEXT          1u
#define VRING_DESC_F_WRITE         2u

/* ID устройств VirtIO (legacy 0x1000..0x103F, modern 0x1040..0x107F) */
#define VIRTIO_DEV_NET_LEGACY      0x1000u
#define VIRTIO_DEV_BLK_LEGACY      0x1001u
#define VIRTIO_DEV_NET_MODERN      0x1041u
#define VIRTIO_DEV_BLK_MODERN      0x1042u
#define VIRTIO_DEV_GPU_MODERN      0x1050u

typedef struct __attribute__((packed)) {
    uint64_t addr;
    uint32_t len;
    uint16_t flags;
    uint16_t next;
} VRING_DESC;

typedef struct __attribute__((packed)) {
    uint16_t flags;
    uint16_t idx;
    uint16_t ring[];
} VRING_AVAIL;

typedef struct __attribute__((packed)) {
    uint32_t id;
    uint32_t len;
} VRING_USED_ELEM;

typedef struct __attribute__((packed)) {
    uint16_t flags;
    uint16_t idx;
    VRING_USED_ELEM ring[];
} VRING_USED;

typedef struct __attribute__((packed)) {
    uint32_t device_feature_select;
    uint32_t device_feature;
    uint32_t driver_feature_select;
    uint32_t driver_feature;
    uint16_t msix_config;
    uint16_t num_queues;
    uint8_t  device_status;
    uint8_t  config_generation;
    uint16_t queue_select;
    uint16_t queue_size;
    uint16_t queue_msix_vector;
    uint16_t queue_enable;
    uint16_t queue_notify_off;
    uint64_t queue_desc;
    uint64_t queue_avail;
    uint64_t queue_used;
} VIRTIO_PCI_COMMON_CFG;

typedef struct {
    const PCI_DEVICE *pci;
    int is_modern;
    volatile VIRTIO_PCI_COMMON_CFG *common;
    volatile uint8_t *notify_base;
    uint32_t notify_off_mul;
    volatile uint8_t *isr;
    volatile uint8_t *device_cfg;
} VIRTIO_DEV;

typedef struct {
    uint16_t size;
    uint16_t last_used_idx;
    uint16_t notify_off;
    VRING_DESC  *desc;
    VRING_AVAIL *avail;
    volatile VRING_USED *used;
} VIRTQ_SPLIT;

#define VIRTIO_MAX_DEVS 16u

void virtio_init(void);
size_t virtio_device_count(void);
VIRTIO_DEV *virtio_get_device(size_t index);
const char *virtio_device_name(uint16_t device_id);

int virtio_setup_split_queue(VIRTIO_DEV *vdev, uint16_t qidx, VIRTQ_SPLIT *vq);
void virtio_notify_queue(VIRTIO_DEV *vdev, uint16_t qidx, const VIRTQ_SPLIT *vq);
int virtio_negotiate_modern(VIRTIO_DEV *vdev, uint32_t req_features_hi);

#endif
