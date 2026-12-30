#ifndef CORBITA_VIRTIO_BLK_H
#define CORBITA_VIRTIO_BLK_H

#include <stdint.h>

#define VIRTIO_BLK_T_IN   0u
#define VIRTIO_BLK_T_OUT  1u

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t reserved;
    uint64_t sector;
} VIRTIO_BLK_REQ;

int virtio_blk_init(void);
int virtio_blk_ready(void);
uint64_t virtio_blk_capacity(void);
int virtio_blk_read_sector(uint32_t lba, uint8_t *buf);
int virtio_blk_write_sector(uint32_t lba, const uint8_t *buf);

#endif
