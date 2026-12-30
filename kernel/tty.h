#ifndef CORBITA_TTY_H
#define CORBITA_TTY_H

#include <stddef.h>

void tty_init(void);
void tty_putc(char c);
void tty_puts(const char *s);
int  tty_read_char(void);
size_t tty_read_line(char *buf, size_t max_len);

#endif
