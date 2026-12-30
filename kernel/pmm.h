#ifndef CORBITA_PMM_H
#define CORBITA_PMM_H

#include <stddef.h>
#include <stdint.h>

#include "bootinfo.h"

#define PMM_FRAME_SIZE 4096ULL

void pmm_init(const CORBITA_BOOT_INFO *boot_info);
uint64_t pmm_alloc_frame(void);
uint64_t pmm_alloc_contiguous(size_t frame_count);
void pmm_free_frame(uint64_t physical_address);
size_t pmm_total_frames(void);
size_t pmm_free_frames(void);
size_t pmm_used_frames(void);

#endif
