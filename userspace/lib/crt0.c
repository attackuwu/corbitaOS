#include <stdint.h>

#include "syscall.h"

extern void shell_main(void);

__attribute__((section(".text.entry"), noreturn))
void _start(void)
{
    shell_main();
    sys_halt();
    for (;;) {
    }
}
