#ifndef CORBITA_USER_CONSOLE_H
#define CORBITA_USER_CONSOLE_H

#include <stddef.h>
#include <stdint.h>

#include "syscall.h"

void con_clear(void);
void con_putc(char c);
void con_puts(const char *s);
void con_write(const char *buffer, size_t length);
void con_set_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr);
void con_set_default_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr);
void con_apply_default_color(void);
int con_get_info(sys_console_info *out);
void con_draw_cursor(int visible, char under_char);
size_t con_columns(void);
size_t con_rows(void);
size_t con_row(void);
size_t con_col(void);
void con_set_cursor(size_t row, size_t col);

#endif
