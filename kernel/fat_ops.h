#ifndef CORBITA_FAT_OPS_H
#define CORBITA_FAT_OPS_H

#include <stdint.h>

typedef struct {
    uint8_t  bootable;
    uint8_t  type;
    uint32_t lba_start;
    uint32_t sector_count;
} MBR_PART_INFO;

int fat_mbr_read(MBR_PART_INFO out[4]);
int fat_mbr_set_partition(uint8_t index, uint8_t type, uint32_t lba_start, uint32_t sector_count);
int fat_format_volume(int is_fat32, uint32_t part_lba, uint32_t total_sectors, const char *label);

int fat_write_file(const char *path, const uint8_t *data, uint32_t len);
int fat_mkdir(const char *path);
int fat_remove(const char *path);
int fat_rename(const char *old_name, const char *new_name);

#endif
