#include <stddef.h>
#include <stdint.h>

#include "ata.h"
#include "bootinfo.h"
#include "console.h"
#include "fat.h"
#include "io.h"
#include "keyboard.h"
#include "string.h"
#include "syscall.h"
#include "fat_ops.h"
#include "pci.h"
#include "pmm.h"
#include "user.h"
#include "virtio.h"
#include "virtio_blk.h"
#include "virtio_net.h"

/*
 * Диспетчер системных вызовов int 0x80.
 *
 * Соглашение о вызовах (пользователь -> ядро):
 *   rax = номер системного вызова, rdi/rsi/rdx/r10 = аргументы, результат в rax.
 * Каждый пользовательский указатель проверяется по отображённым областям
 * пользователя, прежде чем ядро к нему обратится.
 */

static const CORBITA_BOOT_INFO *g_boot_info;

void syscall_init(const CORBITA_BOOT_INFO *boot_info)
{
    g_boot_info = boot_info;
}

static int user_range_ok(uint64_t address, uint64_t length)
{
    uint64_t end;

    if (length == 0ULL) {
        return 1;
    }
    end = address + length;
    if (end < address) {
        return 0;
    }
    if (address >= USER_CODE_BASE && end <= user_image_end()) {
        return 1;
    }
    if (address >= USER_STACK_BASE && end <= USER_STACK_TOP) {
        return 1;
    }
    return 0;
}

static int copy_user_string(char *dst, size_t max_len, uint64_t user_ptr)
{
    size_t i;

    if (dst == NULL || max_len == 0) {
        return -1;
    }
    for (i = 0; i < max_len; ++i) {
        char c;

        if (!user_range_ok(user_ptr + i, 1ULL)) {
            dst[i] = '\0';
            return -1;
        }
        c = *(const char *)(uintptr_t)(user_ptr + i);
        dst[i] = c;
        if (c == '\0') {
            return 0;
        }
    }
    dst[max_len - 1u] = '\0';
    return -1;
}

static long sys_write(uint64_t user_ptr, uint64_t length)
{
    const char *s = (const char *)(uintptr_t)user_ptr;
    uint64_t i;

    if (!user_range_ok(user_ptr, length)) {
        return SYS_ERR_INVALID;
    }
    console_begin_batch();
    for (i = 0; i < length; ++i) {
        console_putc(s[i]);
    }
    console_end_batch();
    return (long)length;
}

static long sys_console_info(uint64_t user_ptr)
{
    CONSOLE_INFO info;
    SYS_CONSOLE_INFO_DATA out;

    if (!user_range_ok(user_ptr, sizeof(out))) {
        return SYS_ERR_INVALID;
    }
    console_get_info(&info);
    memset(&out, 0, sizeof(out));
    out.framebuffer = (uint32_t)(info.framebuffer ? 1 : 0);
    out.fb_base = (uint64_t)(uintptr_t)info.fb_base;
    out.fb_width = info.fb_width;
    out.fb_height = info.fb_height;
    out.fb_pitch = info.fb_pitch;
    out.fb_format = info.fb_format;
    out.cols = (uint64_t)info.cols;
    out.rows = (uint64_t)info.rows;
    out.row = (uint64_t)info.row;
    out.col = (uint64_t)info.col;
    memcpy((void *)(uintptr_t)user_ptr, &out, sizeof(out));
    return 0;
}

static long sys_boot_info(uint64_t user_ptr, uint64_t size)
{
    size_t copy_size;

    if (g_boot_info == NULL) {
        return SYS_ERR_INVALID;
    }
    copy_size = sizeof(CORBITA_BOOT_INFO);
    if (size < copy_size) {
        copy_size = (size_t)size;
    }
    if (!user_range_ok(user_ptr, copy_size)) {
        return SYS_ERR_INVALID;
    }
    memcpy((void *)(uintptr_t)user_ptr, g_boot_info, copy_size);
    return (long)copy_size;
}

static long sys_fsinfo(uint64_t user_ptr)
{
    const FAT_FS *fs = fat_fs();
    SYS_FSINFO_DATA out;

    if (!user_range_ok(user_ptr, sizeof(out))) {
        return SYS_ERR_INVALID;
    }
    memset(&out, 0, sizeof(out));
    out.mounted = (uint32_t)(fs->mounted ? 1 : 0);
    out.is_fat32 = (uint32_t)(fs->is_fat32 ? 1 : 0);
    out.part_lba = fs->part_lba;
    out.sectors_per_cluster = fs->sectors_per_cluster;
    out.reserved_sectors = fs->reserved_sectors;
    out.fat_count = fs->fat_count;
    out.fat_size = fs->fat_size;
    out.root_dir_entries = fs->root_dir_entries;
    out.root_dir_sectors = fs->root_dir_sectors;
    out.root_cluster = fs->root_cluster;
    out.fat_lba = fs->fat_lba;
    out.first_data_lba = fs->first_data_lba;
    out.total_sectors = fs->total_sectors;
    out.cwd_cluster = fs->cwd_cluster;
    out.ata_io = ata_current_io();
    out.ata_slave = ata_current_slave();
    memcpy((void *)(uintptr_t)user_ptr, &out, sizeof(out));
    return 0;
}

static long sys_getcwd(uint64_t user_ptr, uint64_t size)
{
    const char *cwd;

    if (!user_range_ok(user_ptr, size)) {
        return SYS_ERR_INVALID;
    }
    if (!fat_fs()->mounted) {
        return SYS_ERR_NOT_MOUNTED;
    }
    cwd = fat_cwd_path();
    if (size == 0ULL) {
        return SYS_ERR_TOO_SMALL;
    }
    str_copy((char *)(uintptr_t)user_ptr, cwd, (size_t)size);
    return 0;
}

static long map_fat_error(int rc)
{
    switch (rc) {
    case FAT_OK:
        return 0;
    case FAT_ERR_NOT_MOUNTED:
        return SYS_ERR_NOT_MOUNTED;
    case FAT_ERR_NOT_FOUND:
        return SYS_ERR_NOT_FOUND;
    case FAT_ERR_NOT_DIR:
        return SYS_ERR_NOT_DIR;
    case FAT_ERR_IS_DIR:
        return SYS_ERR_IS_DIR;
    case FAT_ERR_IO:
    default:
        return SYS_ERR_IO;
    }
}

static long sys_chdir(uint64_t path_ptr)
{
    char path[SYS_MAX_PATH];

    if (copy_user_string(path, sizeof(path), path_ptr) != 0) {
        return SYS_ERR_INVALID;
    }
    return map_fat_error(fat_chdir(path));
}

typedef struct {
    SYS_DIRENT *entries;
    uint64_t count;
    uint64_t max;
} SYS_LIST_CTX;

static int sys_list_callback(const char *name, uint8_t attr, uint32_t first_cluster,
                             uint32_t size, void *ctx_ptr)
{
    SYS_LIST_CTX *ctx = (SYS_LIST_CTX *)ctx_ptr;
    SYS_DIRENT *entry;

    (void)first_cluster;
    if (ctx->count >= ctx->max) {
        return 1;
    }
    entry = &ctx->entries[ctx->count];
    memset(entry, 0, sizeof(*entry));
    str_copy(entry->name, name, sizeof(entry->name));
    entry->attr = attr;
    entry->size = size;
    ++ctx->count;
    return 0;
}

static long sys_list(uint64_t path_ptr, uint64_t buf_ptr, uint64_t max)
{
    const FAT_FS *fs = fat_fs();
    char path[SYS_MAX_PATH];
    uint32_t start_cluster;
    SYS_LIST_CTX ctx;

    if (!fs->mounted) {
        return SYS_ERR_NOT_MOUNTED;
    }
    if (max == 0ULL) {
        return 0;
    }
    if (max > 64ULL || !user_range_ok(buf_ptr, max * sizeof(SYS_DIRENT))) {
        return SYS_ERR_INVALID;
    }
    start_cluster = fs->cwd_cluster;
    if (path_ptr != 0ULL) {
        uint32_t cluster;
        uint8_t attr;
        uint32_t size;
        const char *base;
        size_t i;

        if (copy_user_string(path, sizeof(path), path_ptr) != 0) {
            return SYS_ERR_INVALID;
        }
        if (path[0] != '\0') {
            if (!fat_resolve_path(path, &cluster, &attr, &size)) {
                return SYS_ERR_NOT_FOUND;
            }
            if ((attr & 0x10u) == 0u) {
                SYS_DIRENT *entry = (SYS_DIRENT *)(uintptr_t)buf_ptr;
                memset(entry, 0, sizeof(*entry));
                base = path;
                for (i = 0; path[i] != '\0'; ++i) {
                    if (path[i] == '/') {
                        base = &path[i + 1];
                    }
                }
                str_copy(entry->name, base, sizeof(entry->name));
                entry->attr = attr;
                entry->size = size;
                return 1;
            }
            start_cluster = cluster;
        }
    }

    ctx.entries = (SYS_DIRENT *)(uintptr_t)buf_ptr;
    ctx.count = 0;
    ctx.max = max;
    fat_iter_dir(start_cluster, sys_list_callback, &ctx);
    return (long)ctx.count;
}

static long sys_read(uint64_t path_ptr, uint64_t buf_ptr, uint64_t max_len,
                     uint64_t total_ptr)
{
    char path[SYS_MAX_PATH];
    uint32_t total = 0;
    uint32_t copied;
    int rc;

    if (max_len > (1ULL << 20)) {
        max_len = 1ULL << 20;
    }
    if (!user_range_ok(buf_ptr, max_len) || !user_range_ok(total_ptr, sizeof(uint32_t))) {
        return SYS_ERR_INVALID;
    }
    if (copy_user_string(path, sizeof(path), path_ptr) != 0) {
        return SYS_ERR_INVALID;
    }
    rc = fat_read_file(path, (void *)(uintptr_t)buf_ptr, (uint32_t)max_len, &total);
    if (rc != FAT_OK) {
        return map_fat_error(rc);
    }
    *(uint32_t *)(uintptr_t)total_ptr = total;
    copied = (total < max_len) ? total : (uint32_t)max_len;
    return (long)copied;
}

static void sys_reboot(void)
{
    __asm__ volatile("cli");
    while ((inb(0x64u) & 0x02u) != 0u) {
        __asm__ volatile("pause");
    }
    outb(0x64u, 0xFEu);
    for (;;) {
        __asm__ volatile("hlt");
    }
}

static void sys_halt(void)
{
    __asm__ volatile("cli");
    for (;;) {
        __asm__ volatile("hlt");
    }
}


static long sys_pci_list(uint64_t buf_ptr, uint64_t max)
{
    size_t total = pci_device_count();
    size_t count = (total < (size_t)max) ? total : (size_t)max;
    SYS_PCI_DEV *out;
    size_t i;

    if (max == 0ULL) {
        return (long)total;
    }
    if (max > 64ULL || !user_range_ok(buf_ptr, max * sizeof(SYS_PCI_DEV))) {
        return SYS_ERR_INVALID;
    }
    out = (SYS_PCI_DEV *)(uintptr_t)buf_ptr;
    for (i = 0u; i < count; ++i) {
        const PCI_DEVICE *p = pci_get_device(i);
        out[i].bus = p->bus;
        out[i].slot = p->slot;
        out[i].func = p->func;
        out[i].class_code = p->class_code;
        out[i].subclass = p->subclass;
        out[i].cap_ptr = p->cap_ptr;
        out[i].vendor_id = p->vendor_id;
        out[i].device_id = p->device_id;
    }
    return (long)count;
}

static long sys_virtio_info(uint64_t buf_ptr)
{
    SYS_VIRTIO_INFO_DATA out;
    size_t n = virtio_device_count();
    size_t i;

    if (!user_range_ok(buf_ptr, sizeof(out))) {
        return SYS_ERR_INVALID;
    }
    memset(&out, 0, sizeof(out));
    if (n > 16u) {
        n = 16u;
    }
    out.count = (uint32_t)n;
    out.blk_ready = (uint32_t)(virtio_blk_ready() ? 1 : 0);
    out.blk_capacity = virtio_blk_capacity();
    out.net_ready = (uint32_t)(virtio_net_ready() ? 1 : 0);
    if (out.net_ready) {
        virtio_net_get_mac(out.net_mac);
    }
    for (i = 0u; i < n; ++i) {
        VIRTIO_DEV *v = virtio_get_device(i);
        out.devs[i].bus = v->pci->bus;
        out.devs[i].slot = v->pci->slot;
        out.devs[i].func = v->pci->func;
        out.devs[i].is_modern = (uint8_t)(v->is_modern ? 1 : 0);
        out.devs[i].device_id = v->pci->device_id;
    }
    memcpy((void *)(uintptr_t)buf_ptr, &out, sizeof(out));
    return 0;
}

static long sys_mem_info(uint64_t buf_ptr)
{
    SYS_MEM_INFO_DATA out;

    if (!user_range_ok(buf_ptr, sizeof(out))) {
        return SYS_ERR_INVALID;
    }
    out.total_frames = (uint64_t)pmm_total_frames();
    out.free_frames = (uint64_t)pmm_free_frames();
    out.used_frames = (uint64_t)pmm_used_frames();
    memcpy((void *)(uintptr_t)buf_ptr, &out, sizeof(out));
    return 0;
}

static long sys_mbr_list(uint64_t buf_ptr)
{
    SYS_MBR_DATA out;
    MBR_PART_INFO parts[4];
    size_t i;

    if (!user_range_ok(buf_ptr, sizeof(out))) {
        return SYS_ERR_INVALID;
    }
    memset(&out, 0, sizeof(out));
    if (virtio_blk_ready()) {
        out.backend = 1u;
    } else if (ata_current_io() != 0u) {
        out.backend = 2u;
    } else {
        out.backend = 0u;
    }
    if (fat_mbr_read(parts)) {
        out.mbr_valid = 1u;
        for (i = 0u; i < 4u; ++i) {
            out.parts[i].bootable = parts[i].bootable;
            out.parts[i].type = parts[i].type;
            out.parts[i].lba_start = parts[i].lba_start;
            out.parts[i].sector_count = parts[i].sector_count;
        }
    }
    memcpy((void *)(uintptr_t)buf_ptr, &out, sizeof(out));
    return 0;
}

static long sys_mbr_set(uint64_t idx, uint64_t type, uint64_t lba_start, uint64_t sectors)
{
    if (idx >= 4ULL || sectors == 0ULL) {
        return SYS_ERR_INVALID;
    }
    return fat_mbr_set_partition((uint8_t)idx, (uint8_t)type, (uint32_t)lba_start, (uint32_t)sectors) ? 0 : SYS_ERR_IO;
}

static long sys_mkfs(uint64_t is_fat32, uint64_t part_lba, uint64_t total_sectors, uint64_t label_ptr)
{
    char label[16];
    memset(label, 0, sizeof(label));
    if (label_ptr != 0ULL) {
        if (copy_user_string(label, sizeof(label), label_ptr) != 0) {
            return SYS_ERR_INVALID;
        }
    }
    if (total_sectors < 4096ULL) {
        return SYS_ERR_INVALID;
    }
    if (!fat_format_volume((int)(is_fat32 != 0ULL), (uint32_t)part_lba, (uint32_t)total_sectors, label)) {
        return SYS_ERR_IO;
    }
    return 0;
}

static long sys_mkdir(uint64_t path_ptr)
{
    char path[SYS_MAX_PATH];
    if (copy_user_string(path, sizeof(path), path_ptr) != 0) return SYS_ERR_INVALID;
    return fat_mkdir(path) ? 0 : SYS_ERR_IO;
}

static long sys_write_file(uint64_t path_ptr, uint64_t data_ptr, uint64_t len)
{
    char path[SYS_MAX_PATH];
    if (len > (1ULL << 20)) return SYS_ERR_INVALID;
    if (len > 0ULL && !user_range_ok(data_ptr, len)) return SYS_ERR_INVALID;
    if (copy_user_string(path, sizeof(path), path_ptr) != 0) return SYS_ERR_INVALID;
    return fat_write_file(path, (const uint8_t *)(uintptr_t)data_ptr, (uint32_t)len) ? (long)len : SYS_ERR_IO;
}

static long sys_remove(uint64_t path_ptr)
{
    char path[SYS_MAX_PATH];
    if (copy_user_string(path, sizeof(path), path_ptr) != 0) return SYS_ERR_INVALID;
    return fat_remove(path) ? 0 : SYS_ERR_NOT_FOUND;
}

static long sys_rename(uint64_t old_ptr, uint64_t new_ptr)
{
    char old_p[SYS_MAX_PATH], new_p[SYS_MAX_PATH];
    if (copy_user_string(old_p, sizeof(old_p), old_ptr) != 0) return SYS_ERR_INVALID;
    if (copy_user_string(new_p, sizeof(new_p), new_ptr) != 0) return SYS_ERR_INVALID;
    return fat_rename(old_p, new_p) ? 0 : SYS_ERR_IO;
}

long syscall_dispatch(TRAP_FRAME *frame)
{
    uint64_t number = frame->rax;
    uint64_t a1 = frame->rdi;
    uint64_t a2 = frame->rsi;
    uint64_t a3 = frame->rdx;
    uint64_t a4 = frame->r10;

    switch (number) {
    case SYS_PUTS:
        return sys_write(a1, a2);
    case SYS_CLEAR:
        console_clear();
        return 0;
    case SYS_GETKEY:
        return (long)kbd_read_key();
    case SYS_SET_COLOR:
        console_set_color((uint8_t)a1, (uint8_t)a2, (uint8_t)a3, (uint8_t)a4);
        return 0;
    case SYS_SET_DEFAULT_COLOR:
        console_set_default_color((uint8_t)a1, (uint8_t)a2, (uint8_t)a3, (uint8_t)a4);
        return 0;
    case SYS_APPLY_DEFAULT_COLOR:
        console_apply_default_color();
        return 0;
    case SYS_CONSOLE_INFO:
        return sys_console_info(a1);
    case SYS_DRAW_CURSOR:
        console_draw_cursor((int)a1, (char)a2);
        return 0;
    case SYS_SET_CURSOR:
        console_set_cursor((size_t)a1, (size_t)a2);
        return 0;
    case SYS_BOOT_INFO:
        return sys_boot_info(a1, a2);
    case SYS_FSINFO:
        return sys_fsinfo(a1);
    case SYS_GETCWD:
        return sys_getcwd(a1, a2);
    case SYS_CHDIR:
        return sys_chdir(a1);
    case SYS_LIST:
        return sys_list(a1, a2, a3);
    case SYS_READ:
        return sys_read(a1, a2, a3, a4);
    case SYS_REBOOT:
        sys_reboot();
        return 0;
    case SYS_HALT:
        sys_halt();
        return 0;
    case SYS_PCI_LIST:
        return sys_pci_list(a1, a2);
    case SYS_VIRTIO_INFO:
        return sys_virtio_info(a1);
    case SYS_MEM_INFO:
        return sys_mem_info(a1);
    case SYS_MBR_LIST:
        return sys_mbr_list(a1);
    case SYS_MBR_SET:
        return sys_mbr_set(a1, a2, a3, a4);
    case SYS_MKFS:
        return sys_mkfs(a1, a2, a3, a4);
    case SYS_MKDIR:
        return sys_mkdir(a1);
    case SYS_WRITE_FILE:
        return sys_write_file(a1, a2, a3);
    case SYS_REMOVE:
        return sys_remove(a1);
    case SYS_RENAME:
        return sys_rename(a1, a2);
    default:
        return SYS_ERR_INVALID;
    }
}
