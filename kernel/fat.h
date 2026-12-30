#ifndef CORBITA_FAT_H
#define CORBITA_FAT_H

#include <stdint.h>

typedef struct {
    int      mounted;
    int      is_fat32;
    uint32_t part_lba;
    uint32_t sectors_per_cluster;
    uint32_t reserved_sectors;
    uint32_t fat_count;
    uint32_t fat_size;
    uint32_t root_dir_entries;
    uint32_t root_dir_sectors;
    uint32_t root_cluster;
    uint32_t fat_lba;
    uint32_t first_data_lba;
    uint32_t total_sectors;
    uint32_t cwd_cluster; /* 0 означает фиксированный корневой каталог FAT16 */
    char     cwd_path[128];
} FAT_FS;

/* Коды результата fat_chdir(). */
#define FAT_OK 0
#define FAT_ERR_NOT_MOUNTED 1
#define FAT_ERR_NOT_FOUND 2
#define FAT_ERR_NOT_DIR 3
#define FAT_ERR_IS_DIR 4
#define FAT_ERR_IO 5

/* Колбэк обхода каталога; ненулевой возврат останавливает обход досрочно. */
typedef int (*fat_dir_cb)(const char *name, uint8_t attr, uint32_t first_cluster,
                          uint32_t size, void *ctx);

int fat_init(void);
const FAT_FS *fat_fs(void);
const char *fat_cwd_path(void);
int fat_chdir(const char *arg);
int fat_resolve_path(const char *path, uint32_t *out_cluster,
                     uint8_t *out_attr, uint32_t *out_size);
int fat_iter_dir(uint32_t start_cluster, fat_dir_cb cb, void *ctx);
int fat_read_file(const char *path, void *buffer, uint32_t max_len, uint32_t *out_size);
uint32_t fat_cluster_to_lba(uint32_t cluster);
uint32_t fat_next_cluster(uint32_t cluster);

#endif
