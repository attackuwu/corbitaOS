#ifndef CORBITA_CONSOLE_H
#define CORBITA_CONSOLE_H

#include <stddef.h>
#include <stdint.h>

#include "bootinfo.h"

typedef struct {
    int framebuffer;
    const uint8_t *fb_base;
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t fb_pitch;
    uint32_t fb_format;
    size_t cols;
    size_t rows;
    size_t row;
    size_t col;
} CONSOLE_INFO;

void console_init(const CORBITA_BOOT_INFO *info);
int console_init_virtio(void);
void console_begin_batch(void);
void console_end_batch(void);
void console_clear(void);
void console_putc(char c);
void console_puts(const char *s);
void console_set_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr);
void console_set_default_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr);
void console_apply_default_color(void);
void console_draw_cursor(int visible, char under_char);

void console_get_info(CONSOLE_INFO *out);
size_t console_columns(void);
size_t console_rows(void);
size_t console_row(void);
size_t console_col(void);
void console_set_cursor(size_t row, size_t col);

#endif
