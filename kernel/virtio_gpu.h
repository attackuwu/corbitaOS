#ifndef CORBITA_VIRTIO_GPU_H
#define CORBITA_VIRTIO_GPU_H

#include <stdint.h>

int virtio_gpu_init(void);
int virtio_gpu_ready(void);
uint32_t virtio_gpu_width(void);
uint32_t virtio_gpu_height(void);
uint32_t virtio_gpu_pitch(void);
uint32_t *virtio_gpu_framebuffer(void);
int virtio_gpu_present(uint32_t x, uint32_t y, uint32_t width, uint32_t height);

#endif
