#include <stddef.h>
#include <stdint.h>

#include "gdt.h"
#include "idt.h"
#include "io.h"
#include "kprintf.h"
#include "string.h"
#include "syscall.h"
#include "trap.h"

/*
 * Таблица дескрипторов прерываний (IDT): шлюзы исключений процессора 0..31
 * (DPL0) и шлюз системного вызова int 0x80 (DPL3). Аппаратные IRQ остаются
 * замаскированными, так как ядро полностью опрашивает устройства
 * (PS/2 клавиатура, ATA PIO, без таймера).
 */

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} IDT_ENTRY;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} IDT_PTR;

static IDT_ENTRY g_idt[256] __attribute__((aligned(16)));

extern uint64_t isr_stub_table[32];
extern void isr128(void);

static const char *const g_exception_names[32] = {
    "Divide Error", "Debug", "NMI", "Breakpoint",
    "Overflow", "Bound Range", "Invalid Opcode", "Device Not Available",
    "Double Fault", "Coprocessor Segment Overrun", "Invalid TSS",
    "Segment Not Present", "Stack-Segment Fault", "General Protection Fault",
    "Page Fault", "Reserved", "x87 Floating-Point", "Alignment Check",
    "Machine Check", "SIMD Floating-Point", "Virtualization",
    "Control Protection", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Hypervisor Injection", "VMM Communication", "Security",
    "Reserved"
};

void idt_set_gate(unsigned int vector, uint64_t handler, uint8_t type_attr)
{
    if (vector >= 256u) {
        return;
    }
    g_idt[vector].offset_low = (uint16_t)(handler & 0xFFFFu);
    g_idt[vector].selector = (uint16_t)GDT_KERNEL_CODE;
    g_idt[vector].ist = 0;
    g_idt[vector].type_attr = type_attr;
    g_idt[vector].offset_mid = (uint16_t)((handler >> 16) & 0xFFFFu);
    g_idt[vector].offset_high = (uint32_t)((handler >> 32) & 0xFFFFFFFFu);
    g_idt[vector].zero = 0;
}

void idt_init(void)
{
    IDT_PTR idtr;
    unsigned int i;

    memset(g_idt, 0, sizeof(g_idt));
    for (i = 0; i < 32u; ++i) {
        idt_set_gate(i, isr_stub_table[i], 0x8Eu); /* присутствует, DPL0, шлюз прерываний */
    }
    idt_set_gate(IDT_VECTOR_SYSCALL, (uint64_t)(uintptr_t)&isr128, 0xEEu); /* DPL3 */

    idtr.limit = (uint16_t)(sizeof(g_idt) - 1u);
    idtr.base = (uint64_t)(uintptr_t)g_idt;
    __asm__ volatile("lidt %0" : : "m"(idtr));

    /* Маскируем все линии IRQ устаревшего PIC; ядро опрашивает устройства. */
    outb(0x21u, 0xFFu);
    outb(0xA1u, 0xFFu);
}

static uint64_t read_cr2(void)
{
    uint64_t value;
    __asm__ volatile("movq %%cr2, %0" : "=r"(value));
    return value;
}

void isr_dispatch(TRAP_FRAME *frame)
{
    if (frame->vector == IDT_VECTOR_SYSCALL) {
        frame->rax = (uint64_t)syscall_dispatch(frame);
        return;
    }

    kprintf("\n[EXCEPTION] %s (vector %llu, error 0x%llx)\n",
            (frame->vector < 32u) ? g_exception_names[frame->vector] : "Unknown",
            frame->vector, frame->error);
    kprintf("  rip=0x%llx cs=0x%llx rflags=0x%llx\n",
            frame->rip, frame->cs, frame->rflags);
    if (frame->vector == 14u) {
        kprintf("  cr2=0x%llx\n", read_cr2());
    }
    if ((frame->cs & 3u) == 3u) {
        kprintf("  user rsp=0x%llx ss=0x%llx\n", frame->rsp, frame->ss);
    } else {
        kprintf("  kernel rsp=0x%llx\n", frame->rsp);
    }

    __asm__ volatile("cli");
    for (;;) {
        __asm__ volatile("hlt");
    }
}
