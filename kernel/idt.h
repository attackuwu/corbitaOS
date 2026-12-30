#ifndef CORBITA_IDT_H
#define CORBITA_IDT_H

#include <stdint.h>

#define IDT_VECTOR_SYSCALL 0x80u

void idt_init(void);
void idt_set_gate(unsigned int vector, uint64_t handler, uint8_t type_attr);

#endif
