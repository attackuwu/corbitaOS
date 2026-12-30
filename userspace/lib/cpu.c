#include "cpu.h"
#include "string.h"

void cpu_get_vendor(char out[13])
{
    uint32_t eax, ebx, ecx, edx;
    cpuid(0u, 0u, &eax, &ebx, &ecx, &edx);
    out[0] = (char)(ebx & 0xFFu);
    out[1] = (char)((ebx >> 8) & 0xFFu);
    out[2] = (char)((ebx >> 16) & 0xFFu);
    out[3] = (char)((ebx >> 24) & 0xFFu);
    out[4] = (char)(edx & 0xFFu);
    out[5] = (char)((edx >> 8) & 0xFFu);
    out[6] = (char)((edx >> 16) & 0xFFu);
    out[7] = (char)((edx >> 24) & 0xFFu);
    out[8] = (char)(ecx & 0xFFu);
    out[9] = (char)((ecx >> 8) & 0xFFu);
    out[10] = (char)((ecx >> 16) & 0xFFu);
    out[11] = (char)((ecx >> 24) & 0xFFu);
    out[12] = '\0';
}

void cpu_get_simd(char *out, size_t max_len)
{
    uint32_t eax, ebx, ecx, edx;
    int first = 1;
    size_t pos = 0;

    out[0] = '\0';
    cpuid(1u, 0u, &eax, &ebx, &ecx, &edx);

    #define APPEND_FEAT(cond, name) do { \
        if (cond) { \
            const char *f_ = (name); \
            if (!first && pos + 1 < max_len) { out[pos++] = '+'; } \
            while (*f_ != '\0' && pos + 1 < max_len) { out[pos++] = *f_++; } \
            out[pos] = '\0'; \
            first = 0; \
        } \
    } while (0)

    APPEND_FEAT((edx & (1u << 25)) != 0u, "SSE");
    APPEND_FEAT((edx & (1u << 26)) != 0u, "SSE2");
    APPEND_FEAT((ecx & (1u << 0))  != 0u, "SSE3");
    APPEND_FEAT((ecx & (1u << 28)) != 0u, "AVX");
    #undef APPEND_FEAT

    if (first) {
        str_copy(out, "none", max_len);
    }
}
