#include <stddef.h>
#include <stdint.h>

#include "pmm.h"
#include "string.h"

/*
 * Менеджер физической памяти (битмап 4-КиБ кадров, окно тождественного
 * отображения ограничено первыми 4 ГиБ физического адресного пространства).
 *
 * Установленный бит означает занятый кадр, сброшенный — свободный.
 * pmm_init() читает карту памяти UEFI от загрузчика, освобождает все
 * переиспользуемые типы областей и затем резервирует всё, что нужно ядру.
 */

#define PMM_MAX_ADDRESS (4ULL * 1024ULL * 1024ULL * 1024ULL)
#define PMM_MAX_FRAMES (PMM_MAX_ADDRESS / PMM_FRAME_SIZE)
#define PMM_BITMAP_WORDS (PMM_MAX_FRAMES / 64u)

/* Должно совпадать с CORBITA_KERNEL_STACK_PAGES в arch/x64/boot/boot.c. */
#define KERNEL_STACK_PAGES 16u

extern char __kernel_start[];
extern char __kernel_end[];

static uint64_t g_bitmap[PMM_BITMAP_WORDS];
static size_t g_total_frames;
static size_t g_free_frames;

static uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint64_t read_u64(const uint8_t *p)
{
    return (uint64_t)read_u32(p) | ((uint64_t)read_u32(p + 4) << 32);
}

static int frame_is_used(uint64_t frame)
{
    return (g_bitmap[frame / 64u] & (1ULL << (frame % 64u))) != 0ULL;
}

static void frame_mark_used(uint64_t frame)
{
    g_bitmap[frame / 64u] |= (1ULL << (frame % 64u));
}

static void frame_mark_free(uint64_t frame)
{
    g_bitmap[frame / 64u] &= ~(1ULL << (frame % 64u));
}

static void pmm_set_region(uint64_t base, uint64_t length, int used)
{
    uint64_t first;
    uint64_t end;
    uint64_t frame;

    if (length == 0ULL) {
        return;
    }
    if (base > PMM_MAX_ADDRESS) {
        return;
    }
    end = base + length;
    if (end < base || end > PMM_MAX_ADDRESS) {
        end = PMM_MAX_ADDRESS;
    }

    first = base / PMM_FRAME_SIZE;
    end = (end + PMM_FRAME_SIZE - 1ULL) / PMM_FRAME_SIZE;
    for (frame = first; frame < end; ++frame) {
        if (used) {
            frame_mark_used(frame);
        } else {
            frame_mark_free(frame);
        }
    }
}

static void pmm_reserve(uint64_t base, uint64_t length)
{
    pmm_set_region(base, length, 1);
}

static void pmm_release(uint64_t base, uint64_t length)
{
    pmm_set_region(base, length, 0);
}

static uint64_t read_cr3(void)
{
    uint64_t value;
    __asm__ volatile("movq %%cr3, %0" : "=r"(value));
    return value;
}

/*
 * Ядро работает на таблицах страниц прошивки, пока vmm_init() не загрузит
 * собственный CR3. Эти таблицы находятся в памяти, которую ExitBootServices()
 * делает переиспользуемой, поэтому резервируем все ещё активные кадры таблиц
 * страниц. Иначе выделение из PMM могло бы обнулить живую таблицу страниц
 * до переключения.
 */
static void pmm_reserve_active_tables(uint64_t table_phys, int level)
{
    uint64_t *table;
    uint64_t entry_mask = 0x000FFFFFFFFFF000ULL;
    uint64_t i;

    if (table_phys == 0ULL || (table_phys & 0xFFFULL) != 0ULL) {
        return;
    }
    pmm_reserve(table_phys, PMM_FRAME_SIZE);
    if (level <= 1) {
        return;
    }
    table = (uint64_t *)(uintptr_t)table_phys;
    for (i = 0; i < 512u; ++i) {
        uint64_t entry = table[i];
        uint64_t next;

        if ((entry & 1ULL) == 0ULL) {
            continue;
        }
        if ((level == 3 || level == 2) && (entry & 0x80ULL) != 0ULL) {
            continue; /* Гигантская страница 1 GiB / 2 MiB, таблиц нижнего уровня нет. */
        }
        next = entry & entry_mask;
        if (next != 0ULL) {
            pmm_reserve_active_tables(next, level - 1);
        }
    }
}

static void pmm_reserve_firmware_tables(void)
{
    uint64_t cr3 = read_cr3() & ~0xFFFULL;
    pmm_reserve_active_tables(cr3, 4);
}

void pmm_init(const CORBITA_BOOT_INFO *boot_info)
{
    uint64_t i;

    memset(g_bitmap, 0xFF, sizeof(g_bitmap));
    g_total_frames = 0;
    g_free_frames = 0;

    if (boot_info != NULL &&
        boot_info->Magic == CORBITA_BOOTINFO_MAGIC &&
        boot_info->MemoryMapAddress != 0ULL &&
        boot_info->MemoryMapCount > 0u &&
        boot_info->MemoryMapDescriptorSize >= 32u) {
        const uint8_t *map = (const uint8_t *)(uintptr_t)boot_info->MemoryMapAddress;

        for (i = 0; i < boot_info->MemoryMapCount; ++i) {
            const uint8_t *desc = map + i * boot_info->MemoryMapDescriptorSize;
            uint32_t type = read_u32(desc);
            uint64_t base = read_u64(desc + 8);
            uint64_t pages = read_u64(desc + 24);
            uint64_t length = pages * PMM_FRAME_SIZE;

            if (type == CORBITA_MEMORY_CONVENTIONAL ||
                type == CORBITA_MEMORY_LOADER_CODE ||
                type == CORBITA_MEMORY_LOADER_DATA ||
                type == CORBITA_MEMORY_BOOT_SERVICES_CODE ||
                type == CORBITA_MEMORY_BOOT_SERVICES_DATA) {
                pmm_release(base, length);
            }
        }

        /* Оставляем область устаревшей нижней памяти нетронутой. */
        pmm_reserve(0ULL, 0x100000ULL);

        /* Образ ядра: .text, .rodata, .data и .bss (включая этот битмап). */
        pmm_reserve((uint64_t)(uintptr_t)__kernel_start,
                    (uint64_t)(uintptr_t)__kernel_end - (uint64_t)(uintptr_t)__kernel_start);

        /* Стек ядра от загрузчика, страница BootInfo и буфер карты памяти. */
        if (boot_info->StackTop > (uint64_t)KERNEL_STACK_PAGES * PMM_FRAME_SIZE) {
            pmm_reserve(boot_info->StackTop - (uint64_t)KERNEL_STACK_PAGES * PMM_FRAME_SIZE,
                        (uint64_t)KERNEL_STACK_PAGES * PMM_FRAME_SIZE);
        }
        pmm_reserve((uint64_t)(uintptr_t)boot_info, sizeof(CORBITA_BOOT_INFO));
        pmm_reserve(boot_info->MemoryMapAddress,
                    (uint64_t)boot_info->MemoryMapCount * boot_info->MemoryMapDescriptorSize);

        /* Фреймбуфер — MMIO: никогда не выдаём его как кадр RAM. */
        if (boot_info->FrameBufferBase != 0ULL && boot_info->FrameBufferSize != 0ULL) {
            pmm_reserve(boot_info->FrameBufferBase, boot_info->FrameBufferSize);
        }

        /* Таблицы страниц прошивки, на которые ссылается CR3 до vmm_init(). */
        pmm_reserve_firmware_tables();
    }

    for (i = 0; i < PMM_MAX_FRAMES; ++i) {
        if (!frame_is_used(i)) {
            ++g_free_frames;
            ++g_total_frames;
        }
    }
}

uint64_t pmm_alloc_frame(void)
{
    size_t word;

    for (word = 0; word < PMM_BITMAP_WORDS; ++word) {
        uint64_t free_bits = ~g_bitmap[word];
        if (free_bits != 0ULL) {
            unsigned int bit = (unsigned int)__builtin_ctzll(free_bits);
            uint64_t frame = (uint64_t)word * 64ULL + bit;

            if (frame >= PMM_MAX_FRAMES) {
                break;
            }
            g_bitmap[word] |= (1ULL << bit);
            if (g_free_frames > 0) {
                --g_free_frames;
            }
            memset((void *)(uintptr_t)(frame * PMM_FRAME_SIZE), 0, PMM_FRAME_SIZE);
            return frame * PMM_FRAME_SIZE;
        }
    }
    return 0ULL;
}

uint64_t pmm_alloc_contiguous(size_t frame_count)
{
    uint64_t frame;
    uint64_t run_start = 0ULL;
    size_t run = 0u;
    size_t i;

    if (frame_count == 0u || frame_count > PMM_MAX_FRAMES) {
        return 0ULL;
    }
    for (frame = 0ULL; frame < PMM_MAX_FRAMES; ++frame) {
        if (frame_is_used(frame)) {
            run = 0u;
            continue;
        }
        if (run == 0u) {
            run_start = frame;
        }
        ++run;
        if (run == frame_count) {
            for (i = 0u; i < frame_count; ++i) {
                frame_mark_used(run_start + i);
                if (g_free_frames > 0u) {
                    --g_free_frames;
                }
                memset((void *)(uintptr_t)((run_start + i) * PMM_FRAME_SIZE),
                       0, PMM_FRAME_SIZE);
            }
            return run_start * PMM_FRAME_SIZE;
        }
    }
    return 0ULL;
}

void pmm_free_frame(uint64_t physical_address)
{
    uint64_t frame = physical_address / PMM_FRAME_SIZE;

    if (frame >= PMM_MAX_FRAMES) {
        return;
    }
    if (frame_is_used(frame)) {
        frame_mark_free(frame);
        ++g_free_frames;
    }
}

size_t pmm_total_frames(void)
{
    return g_total_frames;
}

size_t pmm_free_frames(void)
{
    return g_free_frames;
}

size_t pmm_used_frames(void)
{
    return g_total_frames - g_free_frames;
}
