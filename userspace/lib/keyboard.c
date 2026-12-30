#include "keyboard.h"
#include "syscall.h"

int kbd_read_key(void)
{
    return (int)syscall4(SYS_GETKEY, 0, 0, 0, 0);
}
