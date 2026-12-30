#include <stddef.h>
#include <stdint.h>

#include "console.h"
#include "syscall.h"

void con_clear(void)
{
    (void)syscall4(SYS_CLEAR, 0, 0, 0, 0);
}

void con_write(const char *buffer, size_t length)
{
    if (buffer == 0 || length == 0) {
        return;
    }
    (void)syscall4(SYS_PUTS, (long)(uintptr_t)buffer, (long)length, 0, 0);
}

void con_putc(char c)
{
    con_write(&c, 1);
}

/* не подключаем string.h в console.c: маленький локальный помощник длины */
static size_t str_length_local(const char *s)
{
    size_t n = 0;
    while (s[n] != '\0') {
        ++n;
    }
    return n;
}

void con_puts(const char *s)
{
    if (s == 0) {
        s = "(null)";
    }
    con_write(s, str_length_local(s));
}

void con_set_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr)
{
    (void)syscall4(SYS_SET_COLOR, r, g, b, vga_attr);
}

void con_set_default_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr)
{
    (void)syscall4(SYS_SET_DEFAULT_COLOR, r, g, b, vga_attr);
}

void con_apply_default_color(void)
{
    (void)syscall4(SYS_APPLY_DEFAULT_COLOR, 0, 0, 0, 0);
}

int con_get_info(sys_console_info *out)
{
    if (out == 0) {
        return (int)SYS_ERR_INVALID;
    }
    return (int)syscall4(SYS_CONSOLE_INFO, (long)(uintptr_t)out, 0, 0, 0);
}

void con_draw_cursor(int visible, char under_char)
{
    (void)syscall4(SYS_DRAW_CURSOR, visible, (unsigned char)under_char, 0, 0);
}

size_t con_columns(void)
{
    sys_console_info info;
    if (con_get_info(&info) != 0) {
        return 80;
    }
    return (size_t)info.cols;
}

size_t con_rows(void)
{
    sys_console_info info;
    if (con_get_info(&info) != 0) {
        return 25;
    }
    return (size_t)info.rows;
}

size_t con_row(void)
{
    sys_console_info info;
    if (con_get_info(&info) != 0) {
        return 0;
    }
    return (size_t)info.row;
}

size_t con_col(void)
{
    sys_console_info info;
    if (con_get_info(&info) != 0) {
        return 0;
    }
    return (size_t)info.col;
}

void con_set_cursor(size_t row, size_t col)
{
    (void)syscall4(SYS_SET_CURSOR, (long)row, (long)col, 0, 0);
}
