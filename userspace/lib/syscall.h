#ifndef CORBITA_USER_SYSCALL_H
#define CORBITA_USER_SYSCALL_H

#include <stdint.h>

/* Номера системных вызовов. Держать в соответствии с kernel/syscall.h. */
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
#define SYS_PCI_LIST 18
#define SYS_VIRTIO_INFO 19
#define SYS_MEM_INFO 20
#define SYS_MBR_LIST 21
#define SYS_MBR_SET 22
#define SYS_MKFS 23
#define SYS_MKDIR 24
#define SYS_WRITE_FILE 25
#define SYS_REMOVE 26
#define SYS_RENAME 27

#define SYS_ERR_NOT_MOUNTED (-1L)
#define SYS_ERR_NOT_FOUND (-2L)
#define SYS_ERR_NOT_DIR (-3L)
#define SYS_ERR_IS_DIR (-4L)
#define SYS_ERR_IO (-5L)
#define SYS_ERR_INVALID (-6L)
#define SYS_ERR_TOO_SMALL (-7L)

#define SYS_MAX_NAME 13u
#define SYS_MAX_PATH 128u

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
} sys_console_info;

typedef struct __attribute__((packed)) {
    char name[SYS_MAX_NAME];
    uint8_t attr;
    uint8_t reserved[3];
    uint32_t size;
} sys_dirent;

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
} sys_fsinfo;

/* Зеркало CORBITA_BOOT_INFO из kernel/bootinfo.h. */
typedef struct {
    uint32_t Magic;
    uint32_t Version;
    uint64_t KernelEntry;
    uint64_t StackTop;
    uint64_t FrameBufferBase;
    uint64_t FrameBufferSize;
    uint32_t HorizontalResolution;
    uint32_t VerticalResolution;
    uint32_t PixelsPerScanLine;
    uint32_t PixelFormat;
    uint32_t RedMask;
    uint32_t GreenMask;
    uint32_t BlueMask;
    uint32_t Reserved;
    uint64_t MemoryMapAddress;
    uint32_t MemoryMapCount;
    uint32_t MemoryMapDescriptorSize;
} sys_boot_info;

typedef char corbita_user_bootinfo_size_must_be_88[
    (sizeof(sys_boot_info) == 88) ? 1 : -1
];

typedef struct __attribute__((packed)) {
    uint8_t  bus;
    uint8_t  slot;
    uint8_t  func;
    uint8_t  class_code;
    uint8_t  subclass;
    uint8_t  cap_ptr;
    uint16_t vendor_id;
    uint16_t device_id;
} sys_pci_dev;

typedef struct __attribute__((packed)) {
    uint8_t  bus;
    uint8_t  slot;
    uint8_t  func;
    uint8_t  is_modern;
    uint16_t device_id;
    uint16_t reserved;
} sys_virtio_entry;

typedef struct __attribute__((packed)) {
    uint32_t count;
    uint32_t blk_ready;
    uint64_t blk_capacity;
    uint32_t net_ready;
    uint8_t  net_mac[6];
    uint16_t reserved;
    sys_virtio_entry devs[16];
} sys_virtio_info;

typedef struct __attribute__((packed)) {
    uint64_t total_frames;
    uint64_t free_frames;
    uint64_t used_frames;
} sys_mem_info;

typedef struct __attribute__((packed)) {
    uint8_t  bootable;
    uint8_t  type;
    uint16_t reserved;
    uint32_t lba_start;
    uint32_t sector_count;
} sys_mbr_entry;

typedef struct __attribute__((packed)) {
    uint32_t backend;
    uint32_t mbr_valid;
    sys_mbr_entry parts[4];
} sys_mbr_data;

long syscall4(long number, long a1, long a2, long a3, long a4);

void sys_reboot(void);
void sys_halt(void);
long sys_get_boot_info(sys_boot_info *info);

#endif
