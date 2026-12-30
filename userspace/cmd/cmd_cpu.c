#include <stddef.h>
#include <stdint.h>

#include "cmd.h"
#include "cpu.h"
#include "stdio.h"

void cmd_cpu(void)
{
    char vendor[13];
    char simd[48];
    uint32_t max_ext = 0, ebx, ecx, edx;

    cpu_get_vendor(vendor);
    cpu_get_simd(simd, sizeof(simd));
    printf("Vendor : %s\n", vendor);
    printf("SIMD   : %s\n", simd);

    cpuid(0x80000000u, 0u, &max_ext, &ebx, &ecx, &edx);
    if (max_ext >= 0x80000004u) {
        char brand[49];
        uint32_t *p = (uint32_t *)brand;
        uint32_t leaf;
        size_t i = 0;

        for (leaf = 0x80000002u; leaf <= 0x80000004u; ++leaf) {
            cpuid(leaf, 0u, &p[0], &p[1], &p[2], &p[3]);
            p += 4;
        }
        brand[48] = '\0';
        while (brand[i] == ' ') {
            ++i;
        }
        printf("Model  : %s\n", brand + i);
    }
}
