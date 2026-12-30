#ifndef CORBITA_USER_CPU_H
#define CORBITA_USER_CPU_H

#include <stddef.h>
#include <stdint.h>

/* CPUID непривилегирован, поэтому пользователь может запрашивать CPU напрямую. */
static inline void cpuid(uint32_t leaf, uint32_t subleaf,
                         uint32_t *eax, uint32_t *ebx,
                         uint32_t *ecx, uint32_t *edx)
{
    __asm__ volatile("cpuid"
                     : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
                     : "a"(leaf), "c"(subleaf));
}

void cpu_get_vendor(char out[13]);
void cpu_get_simd(char *out, size_t max_len);

#endif
