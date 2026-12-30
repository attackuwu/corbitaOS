#ifndef CORBITA_VIRTIO_NET_H
#define CORBITA_VIRTIO_NET_H

#include <stddef.h>
#include <stdint.h>

#define VIRTIO_NET_HDR_SIZE 12u
#define VIRTIO_NET_MAX_FRAME 1514u
#define VIRTIO_NET_RX_BUFS 8u

typedef struct __attribute__((packed)) {
    uint8_t  flags;
    uint8_t  gso_type;
    uint16_t hdr_len;
    uint16_t gso_size;
    uint16_t csum_start;
    uint16_t csum_offset;
    uint16_t num_buffers;
} VIRTIO_NET_HDR;

int virtio_net_init(void);
int virtio_net_ready(void);
void virtio_net_get_mac(uint8_t out[6]);
int virtio_net_send(const void *frame, uint16_t len);
int virtio_net_recv(void *buf, uint16_t max_len);

#endif
