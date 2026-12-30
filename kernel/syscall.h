#ifndef CORBITA_SYSCALL_H
#define CORBITA_SYSCALL_H

#include <stdint.h>

#include "bootinfo.h"
#include "trap.h"

/*
 * System call numbers and shared userspace ABI. Keep in sync with
 * userspace/lib/syscall.h.
 */
#define SYS_PUTS 1
#define SYS_CLEAR 2
#define SYS_GETKEY 3
#define SYS_SET_COLOR 4
#define SYS_SET_DEFAULT_COLOR 5
#define SYS_APPLY_DEFAULT_COLOR 6
#define SYS_CONSOLE_INFO 7
#define SYS_DRAW_CURSOR 8
#define SYS_SET_CURSOR 9
#define SYS_BOOT_INFO 10
#define SYS_FSINFO 11
#define SYS_GETCWD 12
#define SYS_CHDIR 13
#define SYS_LIST 14
#define SYS_READ 15
#define SYS_REBOOT 16
#define SYS_HALT 17

#define SYS_ERR_NOT_MOUNTED (-1L)
#define SYS_ERR_NOT_FOUND (-2L)
#define SYS_ERR_NOT_DIR (-3L)
#define SYS_ERR_IS_DIR (-4L)
#define SYS_ERR_IO (-5L)
#define SYS_ERR_INVALID (-6L)
#define SYS_ERR_TOO_SMALL (-7L)

typedef struct __attribute__((packed)) {
    uint32_t framebuffer;
    uint64_t fb_base;
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t fb_pitch;
    uint32_t fb_format;
    uint64_t cols;
    uint64_t rows;
    uint64_t row;
    uint64_t col;
} SYS_CONSOLE_INFO_DATA;

#define SYS_MAX_NAME 13u
#define SYS_MAX_PATH 128u

typedef struct __attribute__((packed)) {
    char name[SYS_MAX_NAME];
    uint8_t attr;
    uint8_t reserved[3];
    uint32_t size;
} SYS_DIRENT;

/* Subset of FAT_FS exposed to userspace through SYS_FSINFO. */
typedef struct __attribute__((packed)) {
    uint32_t mounted;
    uint32_t is_fat32;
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
    uint32_t cwd_cluster;
    uint32_t ata_io;
    uint32_t ata_slave;
} SYS_FSINFO_DATA;

void syscall_init(const CORBITA_BOOT_INFO *boot_info);
long syscall_dispatch(TRAP_FRAME *frame);

#endif
