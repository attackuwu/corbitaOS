#include <stddef.h>
#include <stdint.h>

#include "ata.h"
#include "bootinfo.h"
#include "console.h"
#include "fat.h"
#include "gdt.h"
#include "idt.h"
#include "kprintf.h"
#include "pmm.h"
#include "syscall.h"
#include "user.h"
#include "vmm.h"

/* ------------------------------------------------------------------------- */
/* Kernel entry                                                              */
/* ------------------------------------------------------------------------- */

#if defined(__GNUC__) || defined(__clang__)
#define CORBITA_ENTRY __attribute__((section(".text.entry"), noreturn))
#else
#define CORBITA_ENTRY
#endif

CORBITA_ENTRY void kmain(const CORBITA_BOOT_INFO *boot_info)
{
    CONSOLE_INFO ci;
    const FAT_FS *fs;
    uint64_t kernel_stack_top = (boot_info != NULL) ? boot_info->StackTop : 0ULL;

    console_init(boot_info);
    console_apply_default_color();
    console_get_info(&ci);

    gdt_init(kernel_stack_top);
    idt_init();
    syscall_init(boot_info);

    kprintf("CorbitaOS x86_64 kernel\n");
    kprintf("-----------------------\n");

    pmm_init(boot_info);
    if (vmm_init() != 0) {
        kprintf("VMM     : initialization failed\n");
        for (;;) {
            __asm__ volatile("cli; hlt");
        }
    }
    kprintf("Memory  : %zu MiB usable, %zu frames free (%zu KiB)\n",
            (pmm_total_frames() * 4u) / 1024u,
            pmm_free_frames(),
            pmm_free_frames() * 4u);
    kprintf("Paging  : 4-level, identity map 0..4 GiB, PML4 @ 0x%llx\n",
            vmm_get_pml4_phys());

    if (boot_info != NULL && boot_info->Magic == CORBITA_BOOTINFO_MAGIC) {
        if (ci.framebuffer) {
            kprintf("Display : framebuffer %ux%u, format %u\n",
                    ci.fb_width, ci.fb_height, ci.fb_format);
        } else {
            kprintf("Display : VGA text mode (framebuffer unavailable)\n");
        }
        kprintf("Entry   : 0x%llx\n", boot_info->KernelEntry);
        kprintf("Stack   : 0x%llx\n", boot_info->StackTop);
    } else {
        kprintf("Display : VGA text mode (no valid boot info)\n");
    }

    if (fat_init()) {
        fs = fat_fs();
        kprintf("FS      : %s mounted (IDE 0x%x %s, LBA %u)\n",
                fs->is_fat32 ? "FAT32" : "FAT16",
                ata_current_io(), ata_current_slave() ? "slave" : "master", fs->part_lba);
    } else {
        kprintf("FS      : no FAT32/FAT16 volume found\n");
    }

    if (user_run_shell() != 0) {
        kprintf("Failed to start userspace shell\n");
    }
    __asm__ volatile("cli");
    for (;;) {
        __asm__ volatile("hlt");
    }
}
