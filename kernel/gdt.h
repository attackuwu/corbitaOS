#ifndef CORBITA_GDT_H
#define CORBITA_GDT_H

#include <stdint.h>

#define GDT_KERNEL_CODE 0x08u
#define GDT_KERNEL_DATA 0x10u
#define GDT_USER_CODE 0x1Bu /* selector 0x18 | RPL 3 */
#define GDT_USER_DATA 0x23u /* selector 0x20 | RPL 3 */
#define GDT_TSS 0x28u

void gdt_init(uint64_t kernel_stack_top);
void gdt_set_kernel_stack(uint64_t kernel_stack_top);
void tss_set_ist(unsigned int index, uint64_t stack_top);

#endif
