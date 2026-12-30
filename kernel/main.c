#include <stddef.h>
#include <stdint.h>

#include "ata.h"
#include "blk.h"
#include "bootinfo.h"
#include "console.h"
#include "fat.h"
#include "gdt.h"
#include "idt.h"
#include "kprintf.h"
#include "pci.h"
#include "pmm.h"
#include "syscall.h"
#include "tty.h"
#include "user.h"
#include "virtio.h"
#include "virtio_blk.h"
#include "virtio_gpu.h"
#include "virtio_net.h"
#include "vmm.h"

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
    size_t i;
    int gpu_active = 0;

    console_init(boot_info);
    tty_init();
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

    pci_init();
    virtio_init();
    kprintf("PCI     : %zu device(s), %zu VirtIO (0x1AF4)\n",
            pci_device_count(), virtio_device_count());
    for (i = 0u; i < virtio_device_count(); ++i) {
        VIRTIO_DEV *v = virtio_get_device(i);
        kprintf("  VirtIO: %02x:%02x.%u id=0x%04x %s [%s]\n",
                v->pci->bus, v->pci->slot, v->pci->func,
                v->pci->device_id,
                virtio_device_name(v->pci->device_id),
                v->is_modern ? "modern 1.0" : "legacy 0.9.5");
    }

    if (virtio_gpu_init() && console_init_virtio()) {
        gpu_active = 1;
        console_get_info(&ci);
        kprintf("Display : virtio-gpu %ux%u, format %u\n",
                ci.fb_width, ci.fb_height, ci.fb_format);
    }

    if (virtio_blk_init()) {
        kprintf("Block   : virtio-blk ready (%llu sectors, %llu MiB)\n",
                (unsigned long long)virtio_blk_capacity(),
                (unsigned long long)(virtio_blk_capacity() / 2048ULL));
    }

    if (boot_info != NULL && boot_info->Magic == CORBITA_BOOTINFO_MAGIC) {
        if (!gpu_active) {
            if (ci.framebuffer) {
                kprintf("Display : framebuffer %ux%u, format %u\n",
                        ci.fb_width, ci.fb_height, ci.fb_format);
            } else {
                kprintf("Display : VGA text mode (framebuffer unavailable)\n");
            }
        }
        kprintf("Entry   : 0x%llx\n", boot_info->KernelEntry);
        kprintf("Stack   : 0x%llx\n", boot_info->StackTop);
    } else if (!gpu_active) {
        kprintf("Display : VGA text mode (no valid boot info)\n");
    }

    if (virtio_net_init()) {
        uint8_t mac[6];
        virtio_net_get_mac(mac);
        kprintf("Net     : virtio-net ready (RX=q0, TX=q1, MAC %02x:%02x:%02x:%02x:%02x:%02x)\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    }

    if (fat_init()) {
        fs = fat_fs();
        kprintf("FS      : %s mounted (%s, LBA %u)\n",
                fs->is_fat32 ? "FAT32" : "FAT16",
                blk_backend_name(), fs->part_lba);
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
