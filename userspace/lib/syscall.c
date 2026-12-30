#include <stdint.h>

#include "syscall.h"

long syscall4(long number, long a1, long a2, long a3, long a4)
{
    long result = number;
    register long r10 __asm__("r10") = a4;

    __asm__ volatile(
        "int $0x80"
        : "+a"(result)
        : "D"(a1), "S"(a2), "d"(a3), "r"(r10)
        : "rcx", "r11", "memory");
    return result;
}

void sys_reboot(void)
{
    (void)syscall4(SYS_REBOOT, 0, 0, 0, 0);
    for (;;) {
    }
}

void sys_halt(void)
{
    (void)syscall4(SYS_HALT, 0, 0, 0, 0);
    for (;;) {
    }
}

long sys_get_boot_info(sys_boot_info *info)
{
    if (info == 0) {
        return SYS_ERR_INVALID;
    }
    return syscall4(SYS_BOOT_INFO, (long)(uintptr_t)info, (long)sizeof(*info), 0, 0);
}
