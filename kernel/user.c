#include <stddef.h>
#include <stdint.h>

#include "fat.h"
#include "gdt.h"
#include "kprintf.h"
#include "pmm.h"
#include "string.h"
#include "user.h"
#include "vmm.h"

/*
 * Загрузчик пользовательских программ.
 *
 * Оболочка хранится на загрузочном томе как плоский бинарник и отображается
 * в выделенный слот PML4 пользователя 4-КиБ страницами с флагом USER. Затем
 * ядро переходит в кольцо 3 через кадр iretq; вернуться в кольцо 0 можно
 * только через шлюз int 0x80.
 */

#define SHELL_PATH "/EFI/CORBITA/SHELL.BIN"

static uint8_t g_image_buf[USER_CODE_MAX_SIZE] __attribute__((aligned(4096)));
static uint64_t g_user_image_end;

uint64_t user_image_end(void)
{
    return g_user_image_end;
}

static void __attribute__((noreturn)) enter_usermode(uint64_t entry, uint64_t stack_top)
{
    __asm__ volatile(
        "cli\n\t"
        "cld\n\t"
        "movw $0x23, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%fs\n\t"
        "movw %%ax, %%gs\n\t"
        :
        :
        : "rax", "memory");

    __asm__ volatile(
        "pushq $0x23\n\t"
        "pushq %0\n\t"
        "pushq $0x2\n\t"
        "pushq $0x1B\n\t"
        "pushq %1\n\t"
        "iretq\n\t"
        :
        : "r"(stack_top), "r"(entry)
        : "memory");

    for (;;) {
        __asm__ volatile("hlt");
    }
}

static int map_zeroed_pages(uint64_t virtual_base, size_t page_count, uint64_t flags)
{
    size_t i;

    for (i = 0; i < page_count; ++i) {
        uint64_t physical = pmm_alloc_frame();

        if (physical == 0ULL) {
            return -1;
        }
        if (vmm_map_page(virtual_base + (uint64_t)i * PMM_FRAME_SIZE, physical, flags) != 0) {
            return -1;
        }
    }
    return 0;
}

int user_run_shell(void)
{
    uint32_t size = 0;
    uint32_t pages;
    uint32_t stack_pages;
    uint32_t i;
    int rc;

    rc = fat_read_file(SHELL_PATH, g_image_buf, (uint32_t)sizeof(g_image_buf), &size);
    if (rc != FAT_OK) {
        kprintf("User    : failed to read %s (error %d)\n", SHELL_PATH, rc);
        return -1;
    }
    if (size == 0u || size > sizeof(g_image_buf)) {
        kprintf("User    : invalid shell image size %u\n", size);
        return -1;
    }

    pages = (size + (uint32_t)PMM_FRAME_SIZE - 1u) / (uint32_t)PMM_FRAME_SIZE;
    for (i = 0; i < pages; ++i) {
        uint64_t physical = pmm_alloc_frame();
        uint32_t offset = i * (uint32_t)PMM_FRAME_SIZE;
        uint32_t chunk = size - offset;
        uint64_t virtual_address = USER_CODE_BASE + (uint64_t)offset;

        if (chunk > PMM_FRAME_SIZE) {
            chunk = (uint32_t)PMM_FRAME_SIZE;
        }
        if (physical == 0ULL) {
            kprintf("User    : out of physical memory while loading shell\n");
            return -1;
        }
        if (vmm_map_page(virtual_address, physical, VMM_USER_FLAGS) != 0) {
            kprintf("User    : failed to map shell page at 0x%llx\n", virtual_address);
            return -1;
        }
        memcpy((void *)(uintptr_t)physical, g_image_buf + offset, chunk);
    }
    g_user_image_end = USER_CODE_BASE + (uint64_t)pages * PMM_FRAME_SIZE;

    stack_pages = (uint32_t)(USER_STACK_SIZE / PMM_FRAME_SIZE);
    if (map_zeroed_pages(USER_STACK_BASE, stack_pages, VMM_USER_FLAGS | VMM_NX) != 0) {
        kprintf("User    : failed to map user stack\n");
        return -1;
    }

    kprintf("User    : shell %u bytes at 0x%llx, stack top 0x%llx\n",
            size, USER_CODE_BASE, USER_STACK_TOP);
    kprintf("Ring    : entering ring 3 (cs=0x1b, ss=0x23)\n");

    enter_usermode(USER_CODE_BASE, USER_STACK_TOP);
}
