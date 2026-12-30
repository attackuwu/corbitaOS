#include <stddef.h>
#include <stdint.h>

#include "gdt.h"
#include "string.h"

/*
 * Глобальная таблица дескрипторов (GDT) для длинного режима x86_64:
 *   0x00 нулевой дескриптор
 *   0x08 код ядра   (DPL0)
 *   0x10 данные ядра (DPL0)
 *   0x18 код пользователя (DPL3)
 *   0x20 данные пользователя (DPL3)
 *   0x28 16-байтовый дескриптор TSS
 */

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} GDT_PTR;

/* 64-битный сегмент состояния задачи TSS (104 байта). */
typedef struct __attribute__((packed)) {
    uint32_t reserved0;
    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist[7];
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iomap_base;
} TSS64;

static uint64_t g_gdt[7] __attribute__((aligned(16)));
static TSS64 g_tss __attribute__((aligned(16)));

static void gdt_set_entry(size_t index, uint64_t base, uint32_t limit,
                          uint8_t access, uint8_t flags)
{
    g_gdt[index] = ((uint64_t)(limit & 0xFFFFu)) |
                   ((base & 0xFFFFFFULL) << 16) |
                   ((uint64_t)access << 40) |
                   ((uint64_t)((limit >> 16) & 0x0Fu) << 48) |
                   ((uint64_t)flags << 52) |
                   (((base >> 24) & 0xFFULL) << 56);
}

static void gdt_set_tss(uint64_t base, uint32_t limit)
{
    uint64_t low;
    uint64_t high;

    low = ((uint64_t)(limit & 0xFFFFu)) |
          ((base & 0xFFFFFFULL) << 16) |
          ((uint64_t)0x89u << 40) | /* присутствует, доступный 64-битный TSS */
          ((uint64_t)((limit >> 16) & 0x0Fu) << 48) |
          (((base >> 24) & 0xFFULL) << 56);
    high = (base >> 32) & 0xFFFFFFFFULL;

    g_gdt[5] = low;
    g_gdt[6] = high;
}

static void gdt_reload_segments(void)
{
    __asm__ volatile(
        "pushq $0x08\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        "movw $0x10, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%fs\n\t"
        "movw %%ax, %%gs\n\t"
        "movw %%ax, %%ss\n\t"
        :
        :
        : "rax", "memory");
}

void gdt_init(uint64_t kernel_stack_top)
{
    GDT_PTR gdtr;

    g_gdt[0] = 0;
    /* Код ядра: P=1, DPL0, S=1, type=1010 (исп./чтение), L=1, G=1. */
    gdt_set_entry(1, 0, 0xFFFFFu, 0x9Au, 0xAu);
    /* Данные ядра: P=1, DPL0, S=1, type=0010 (чтение/запись), DB=1, G=1. */
    gdt_set_entry(2, 0, 0xFFFFFu, 0x92u, 0xCu);
    /* Код пользователя: DPL3. */
    gdt_set_entry(3, 0, 0xFFFFFu, 0xFAu, 0xAu);
    /* Данные пользователя: DPL3. */
    gdt_set_entry(4, 0, 0xFFFFFu, 0xF2u, 0xCu);

    memset(&g_tss, 0, sizeof(g_tss));
    g_tss.rsp0 = kernel_stack_top;
    g_tss.iomap_base = (uint16_t)sizeof(TSS64);
    gdt_set_tss((uint64_t)(uintptr_t)&g_tss, (uint32_t)(sizeof(TSS64) - 1u));

    gdtr.limit = (uint16_t)(sizeof(g_gdt) - 1u);
    gdtr.base = (uint64_t)(uintptr_t)g_gdt;
    __asm__ volatile("lgdt %0" : : "m"(gdtr));

    gdt_reload_segments();
    __asm__ volatile("ltr %0" : : "r"((uint16_t)GDT_TSS));
}

void gdt_set_kernel_stack(uint64_t kernel_stack_top)
{
    g_tss.rsp0 = kernel_stack_top;
}

void tss_set_ist(unsigned int index, uint64_t stack_top)
{
    if (index >= 1u && index <= 7u) {
        g_tss.ist[index - 1u] = stack_top;
    }
}
