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
#include "user.h"

/*
 * int 0x80 system call dispatcher.
 *
 * Calling convention (userspace -> kernel):
 *   rax = syscall number, rdi/rsi/rdx/r10 = arguments, result in rax.
 * Every user pointer is checked against the mapped userspace regions before
 * the kernel dereferences it.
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
    for (i = 0; i < length; ++i) {
        console_putc(s[i]);
    }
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
    default:
        return SYS_ERR_INVALID;
    }
}
