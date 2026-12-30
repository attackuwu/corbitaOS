#include "console.h"
#include "font8x16.h"
#include "io.h"
#include "virtio_gpu.h"

/*
 * Текстовая консоль: фреймбуфер GOP (шрифт 8x16 с масштабом 2x) с запасным
 * вариантом в виде устаревшего текстового буфера VGA (80x25, CP437).
 */

#define VGA_WIDTH 80u
#define VGA_HEIGHT 25u
#define VGA_TAB_WIDTH 4u
#define VGA_ATTRIBUTE 0x07u /* светло-серый на чёрном */
#define VGA_MEMORY ((volatile uint16_t *)(uintptr_t)0xB8000u)

#define FB_FONT_WIDTH 8u
#define FB_FONT_HEIGHT 16u
#define FB_FONT_SCALE 2u
#define FB_CELL_WIDTH (FB_FONT_WIDTH * FB_FONT_SCALE)
#define FB_CELL_HEIGHT (FB_FONT_HEIGHT * FB_FONT_SCALE)

/* Состояние текстового режима VGA. */
static size_t g_vga_row;
static size_t g_vga_col;
static uint8_t g_vga_attribute = VGA_ATTRIBUTE;

/* Состояние фреймбуфера. */
static int g_use_fb;
static uint32_t *g_fb_base;
static uint32_t g_fb_width;
static uint32_t g_fb_height;
static uint32_t g_fb_pitch;
static uint32_t g_fb_format;
static uint32_t g_fb_red_mask;
static uint32_t g_fb_green_mask;
static uint32_t g_fb_blue_mask;
static uint32_t g_fb_fg;
static uint32_t g_fb_bg;
static size_t g_fb_cols;
static size_t g_fb_rows;
static size_t g_fb_row;
static size_t g_fb_col;

/* Состояние вывода через virtio-gpu (controlq). */
static size_t g_saved_fg_init = 0;
static uint32_t g_shell_fg_fb;
static uint8_t g_shell_fg_vga = VGA_ATTRIBUTE;
static int g_gpu_mode;
static int g_gpu_batch;
static int g_gpu_dirty;
static uint32_t g_gpu_dx0;
static uint32_t g_gpu_dy0;
static uint32_t g_gpu_dx1;
static uint32_t g_gpu_dy1;

/* ------------------------------------------------------------------------- */
/* Устаревший текстовый режим VGA                                            */
/* ------------------------------------------------------------------------- */

static inline uint16_t vga_entry(char c, uint8_t attribute)
{
    return (uint16_t)(uint8_t)c | ((uint16_t)attribute << 8);
}

static void vga_update_cursor(void)
{
    uint16_t pos;

    if (g_vga_row >= VGA_HEIGHT || g_vga_col >= VGA_WIDTH) {
        return;
    }

    pos = (uint16_t)(g_vga_row * VGA_WIDTH + g_vga_col);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFFu));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFFu));
}

static void vga_scroll(void)
{
    size_t row;
    size_t col;

    for (row = 1; row < VGA_HEIGHT; ++row) {
        for (col = 0; col < VGA_WIDTH; ++col) {
            VGA_MEMORY[(row - 1) * VGA_WIDTH + col] =
                VGA_MEMORY[row * VGA_WIDTH + col];
        }
    }

    for (col = 0; col < VGA_WIDTH; ++col) {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + col] =
            vga_entry(' ', g_vga_attribute);
    }

    g_vga_row = VGA_HEIGHT - 1;
}

static void vga_clear(void)
{
    size_t i;

    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT; ++i) {
        VGA_MEMORY[i] = vga_entry(' ', g_vga_attribute);
    }

    g_vga_row = 0;
    g_vga_col = 0;
    vga_update_cursor();
}

static void vga_putc(char c)
{
    if (c == '\n') {
        g_vga_col = 0;
        ++g_vga_row;
    } else if (c == '\r') {
        g_vga_col = 0;
    } else if (c == '\t') {
        do {
            vga_putc(' ');
        } while (g_vga_col % VGA_TAB_WIDTH != 0 && g_vga_col != 0);
        return;
    } else if (c == '\b') {
        if (g_vga_col > 0) {
            --g_vga_col;
        } else if (g_vga_row > 0) {
            --g_vga_row;
            g_vga_col = VGA_WIDTH - 1;
        } else {
            vga_update_cursor();
            return;
        }
        VGA_MEMORY[g_vga_row * VGA_WIDTH + g_vga_col] =
            vga_entry(' ', g_vga_attribute);
        vga_update_cursor();
        return;
    } else if ((unsigned char)c < 0x20u || (unsigned char)c == 0x7Fu) {
        return;
    } else {
        VGA_MEMORY[g_vga_row * VGA_WIDTH + g_vga_col] =
            vga_entry(c, g_vga_attribute);
        ++g_vga_col;
    }

    if (g_vga_col >= VGA_WIDTH) {
        g_vga_col = 0;
        ++g_vga_row;
    }
    if (g_vga_row >= VGA_HEIGHT) {
        vga_scroll();
    }

    vga_update_cursor();
}

static void vga_puts(const char *s)
{
    if (s == NULL) {
        s = "(null)";
    }
    while (*s != '\0') {
        vga_putc(*s++);
    }
}

/* ------------------------------------------------------------------------- */
/* Фреймбуфер GOP                                                            */
/* ------------------------------------------------------------------------- */

static uint32_t fb_scale_channel(uint32_t mask, uint8_t value)
{
    uint32_t shift;
    uint32_t max;

    if (mask == 0u) {
        return 0u;
    }
    shift = 0u;
    while (shift < 32u && (mask & (1u << shift)) == 0u) {
        ++shift;
    }
    if (shift == 32u) {
        return 0u;
    }
    max = mask >> shift;
    if (max == 0u) {
        return 0u;
    }
    return (((uint32_t)value * max + 127u) / 255u) << shift;
}

static uint32_t fb_make_color(uint8_t r, uint8_t g, uint8_t b)
{
    /* True Color B8G8R8X8: в памяти [B, G, R, X], в uint32_t 0x00RRGGBB. */
    if (g_fb_format == CORBITA_PIXEL_BGR_RESERVED) {
        return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }
    if (g_fb_format == CORBITA_PIXEL_RGB_RESERVED) {
        return ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
    }
    return fb_scale_channel(g_fb_red_mask, r) |
           fb_scale_channel(g_fb_green_mask, g) |
           fb_scale_channel(g_fb_blue_mask, b);
}

static int fb_init(const CORBITA_BOOT_INFO *info)
{
    uint64_t pitch;
    uint64_t required;

    if (info == NULL || info->FrameBufferBase == 0ULL) {
        return 0;
    }
    if (info->HorizontalResolution < FB_CELL_WIDTH ||
        info->VerticalResolution < FB_CELL_HEIGHT) {
        return 0;
    }
    if (info->PixelsPerScanLine < info->HorizontalResolution) {
        return 0;
    }
    if (info->PixelFormat > CORBITA_PIXEL_BITMASK) {
        return 0;
    }
    if (info->PixelFormat == CORBITA_PIXEL_BITMASK &&
        (info->RedMask == 0u || info->GreenMask == 0u || info->BlueMask == 0u)) {
        return 0;
    }

    pitch = (uint64_t)info->PixelsPerScanLine * 4ULL;
    required = pitch * (uint64_t)info->VerticalResolution;
    if (info->FrameBufferSize != 0ULL && info->FrameBufferSize < required) {
        return 0;
    }

    g_fb_base = (uint32_t *)(uintptr_t)info->FrameBufferBase;
    g_fb_width = info->HorizontalResolution;
    g_fb_height = info->VerticalResolution;
    g_fb_pitch = (uint32_t)pitch;
    g_fb_format = info->PixelFormat;
    g_fb_red_mask = info->RedMask;
    g_fb_green_mask = info->GreenMask;
    g_fb_blue_mask = info->BlueMask;
    g_fb_cols = (size_t)(g_fb_width / FB_CELL_WIDTH);
    g_fb_rows = (size_t)(g_fb_height / FB_CELL_HEIGHT);
    g_fb_row = 0;
    g_fb_col = 0;

    if (g_fb_cols == 0 || g_fb_rows == 0) {
        return 0;
    }

    g_fb_fg = fb_make_color(255u, 255u, 255u);
    g_fb_bg = fb_make_color(0u, 0u, 0u);
    return 1;
}

static void fb_mark_dirty(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    uint32_t x1;
    uint32_t y1;

    if (!g_gpu_mode || width == 0u || height == 0u) {
        return;
    }
    if (x >= g_fb_width || y >= g_fb_height) {
        return;
    }
    if (width > g_fb_width - x) {
        width = g_fb_width - x;
    }
    if (height > g_fb_height - y) {
        height = g_fb_height - y;
    }
    x1 = x + width;
    y1 = y + height;
    if (!g_gpu_dirty) {
        g_gpu_dx0 = x;
        g_gpu_dy0 = y;
        g_gpu_dx1 = x1;
        g_gpu_dy1 = y1;
        g_gpu_dirty = 1;
    } else {
        if (x < g_gpu_dx0) g_gpu_dx0 = x;
        if (y < g_gpu_dy0) g_gpu_dy0 = y;
        if (x1 > g_gpu_dx1) g_gpu_dx1 = x1;
        if (y1 > g_gpu_dy1) g_gpu_dy1 = y1;
    }
}

static void gpu_present_dirty(void)
{
    if (!g_gpu_mode || !g_gpu_dirty || g_gpu_batch > 0) {
        return;
    }
    if (virtio_gpu_present(g_gpu_dx0, g_gpu_dy0,
                           g_gpu_dx1 - g_gpu_dx0,
                           g_gpu_dy1 - g_gpu_dy0)) {
        g_gpu_dirty = 0;
    }
}

static inline volatile uint32_t *fb_row_pointer(uint32_t y)
{
    return (volatile uint32_t *)(g_fb_base + (size_t)y * (g_fb_pitch / 4u));
}

static void fb_fill(uint32_t x, uint32_t y, uint32_t width, uint32_t height,
                    uint32_t color)
{
    uint32_t yy;
    uint32_t xx;

    fb_mark_dirty(x, y, width, height);
    for (yy = 0; yy < height; ++yy) {
        volatile uint32_t *dst;

        dst = fb_row_pointer(y + yy) + x;
        for (xx = 0; xx < width; ++xx) {
            dst[xx] = color;
        }
    }
}

static void fb_clear(void)
{
    fb_fill(0u, 0u, g_fb_width, g_fb_height, g_fb_bg);
    g_fb_row = 0;
    g_fb_col = 0;
}

static void fb_scroll(void)
{
    uint32_t moved_rows;
    uint32_t y;
    uint32_t x;
    uint32_t last_row_y;

    moved_rows = (uint32_t)(g_fb_rows - 1) * FB_CELL_HEIGHT;
    for (y = 0; y < moved_rows; ++y) {
        volatile uint32_t *dst;
        volatile uint32_t *src;

        dst = fb_row_pointer(y);
        src = fb_row_pointer(y + FB_CELL_HEIGHT);
        for (x = 0; x < g_fb_width; ++x) {
            dst[x] = src[x];
        }
    }

    last_row_y = moved_rows;
    fb_fill(0u, last_row_y, g_fb_width, FB_CELL_HEIGHT, g_fb_bg);
    fb_mark_dirty(0u, 0u, g_fb_width, g_fb_height);
    g_fb_row = g_fb_rows - 1;
}

static void fb_draw_cell(size_t col, size_t row, char c)
{
    uint32_t glyph;
    uint32_t x0;
    uint32_t y0;
    uint32_t fx;
    uint32_t fy;
    uint32_t sy;

    glyph = ((unsigned char)c >= 32u && (unsigned char)c <= 126u)
                ? (uint32_t)((unsigned char)c - 32u)
                : (uint32_t)('?' - 32);

    x0 = (uint32_t)(col * FB_CELL_WIDTH);
    y0 = (uint32_t)(row * FB_CELL_HEIGHT);
    fb_mark_dirty(x0, y0, FB_CELL_WIDTH, FB_CELL_HEIGHT);

    for (fy = 0; fy < FB_FONT_HEIGHT; ++fy) {
        uint8_t bits;

        bits = g_font8x16[glyph][fy];
        for (sy = 0; sy < FB_FONT_SCALE; ++sy) {
            volatile uint32_t *dst;

            dst = fb_row_pointer(y0 + fy * FB_FONT_SCALE + sy) + x0;
            for (fx = 0; fx < FB_FONT_WIDTH; ++fx) {
                uint32_t color;

                color = ((bits & (uint8_t)(0x80u >> fx)) != 0u)
                            ? g_fb_fg
                            : g_fb_bg;
                dst[fx * FB_FONT_SCALE] = color;
                dst[fx * FB_FONT_SCALE + 1u] = color;
            }
        }
    }
}

static void fb_putc(char c)
{
    if (c == '\n') {
        g_fb_col = 0;
        ++g_fb_row;
    } else if (c == '\r') {
        g_fb_col = 0;
    } else if (c == '\t') {
        do {
            fb_putc(' ');
        } while (g_fb_col % VGA_TAB_WIDTH != 0 && g_fb_col != 0);
        return;
    } else if (c == '\b') {
        if (g_fb_col > 0) {
            --g_fb_col;
        } else if (g_fb_row > 0) {
            --g_fb_row;
            g_fb_col = g_fb_cols - 1;
        } else {
            return;
        }
        fb_draw_cell(g_fb_col, g_fb_row, ' ');
        return;
    } else if ((unsigned char)c < 0x20u || (unsigned char)c == 0x7Fu) {
        return;
    } else {
        fb_draw_cell(g_fb_col, g_fb_row, c);
        ++g_fb_col;
    }

    if (g_fb_col >= g_fb_cols) {
        g_fb_col = 0;
        ++g_fb_row;
    }
    if (g_fb_row >= g_fb_rows) {
        fb_scroll();
    }
}

static void fb_puts(const char *s)
{
    if (s == NULL) {
        s = "(null)";
    }
    while (*s != '\0') {
        fb_putc(*s++);
    }
}

/* ------------------------------------------------------------------------- */
/* Единый API консоли                                                        */
/* ------------------------------------------------------------------------- */

void console_init(const CORBITA_BOOT_INFO *info)
{
    g_use_fb = 0;
    g_gpu_mode = 0;
    g_gpu_dirty = 0;
    g_gpu_batch = 0;

    if (info != NULL &&
        info->Magic == CORBITA_BOOTINFO_MAGIC &&
        info->Version == CORBITA_BOOTINFO_VERSION &&
        fb_init(info)) {
        g_use_fb = 1;
        fb_clear();
        return;
    }

    vga_clear();
}

int console_init_virtio(void)
{
    uint32_t *base;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint64_t required;

    if (!virtio_gpu_ready()) {
        return 0;
    }
    base = virtio_gpu_framebuffer();
    width = virtio_gpu_width();
    height = virtio_gpu_height();
    pitch = virtio_gpu_pitch();
    if (base == NULL || width < FB_CELL_WIDTH || height < FB_CELL_HEIGHT ||
        pitch < width * 4u) {
        return 0;
    }
    required = (uint64_t)pitch * (uint64_t)height;
    if (required > 0xC0000000ULL) {
        return 0;
    }

    g_fb_base = base;
    g_fb_width = width;
    g_fb_height = height;
    g_fb_pitch = pitch;
    g_fb_format = CORBITA_PIXEL_BGR_RESERVED;
    g_fb_red_mask = 0u;
    g_fb_green_mask = 0u;
    g_fb_blue_mask = 0u;
    g_fb_cols = (size_t)(g_fb_width / FB_CELL_WIDTH);
    g_fb_rows = (size_t)(g_fb_height / FB_CELL_HEIGHT);
    g_fb_row = 0;
    g_fb_col = 0;
    if (g_fb_cols == 0 || g_fb_rows == 0) {
        return 0;
    }
    g_fb_fg = fb_make_color(255u, 255u, 255u);
    g_fb_bg = fb_make_color(0u, 0u, 0u);
    g_gpu_mode = 1;
    g_gpu_dirty = 0;
    g_gpu_batch = 0;
    g_saved_fg_init = 0;
    g_use_fb = 1;
    fb_clear();
    gpu_present_dirty();
    return 1;
}

void console_begin_batch(void)
{
    ++g_gpu_batch;
}

void console_end_batch(void)
{
    if (g_gpu_batch > 0) {
        --g_gpu_batch;
    }
    if (g_gpu_batch == 0) {
        gpu_present_dirty();
    }
}

void console_clear(void)
{
    console_begin_batch();
    if (g_use_fb) {
        fb_clear();
    } else {
        vga_clear();
    }
    console_end_batch();
}

void console_putc(char c)
{
    console_begin_batch();
    if (g_use_fb) {
        fb_putc(c);
    } else {
        vga_putc(c);
    }
    console_end_batch();
}

void console_puts(const char *s)
{
    console_begin_batch();
    if (g_use_fb) {
        fb_puts(s);
    } else {
        vga_puts(s);
    }
    console_end_batch();
}

void console_set_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr)
{
    if (g_use_fb) {
        g_fb_fg = fb_make_color(r, g, b);
    } else {
        g_vga_attribute = vga_attr;
    }
}

void console_apply_default_color(void)
{
    if (g_use_fb) {
        if (!g_saved_fg_init) {
            g_shell_fg_fb = fb_make_color(255u, 255u, 255u);
            g_saved_fg_init = 1;
        }
        g_fb_fg = g_shell_fg_fb;
    } else {
        g_vga_attribute = g_shell_fg_vga;
    }
}

static void fb_invert_cell_cursor(size_t col, size_t row, char c)
{
    uint32_t old_fg;
    uint32_t old_bg;

    if (!g_use_fb || col >= g_fb_cols || row >= g_fb_rows) {
        return;
    }
    old_fg = g_fb_fg;
    old_bg = g_fb_bg;
    g_fb_fg = old_bg;
    g_fb_bg = old_fg;
    fb_draw_cell(col, row, c ? c : ' ');
    g_fb_fg = old_fg;
    g_fb_bg = old_bg;
}

void console_draw_cursor(int visible, char under_char)
{
    console_begin_batch();
    if (g_use_fb) {
        if (g_fb_col < g_fb_cols && g_fb_row < g_fb_rows) {
            if (visible) {
                fb_invert_cell_cursor(g_fb_col, g_fb_row, under_char);
            } else {
                fb_draw_cell(g_fb_col, g_fb_row, under_char ? under_char : ' ');
            }
        }
    } else {
        vga_update_cursor();
    }
    console_end_batch();
}

void console_set_default_color(uint8_t r, uint8_t g, uint8_t b, uint8_t vga_attr)
{
    g_shell_fg_fb = fb_make_color(r, g, b);
    g_shell_fg_vga = vga_attr;
    g_saved_fg_init = 1;
    console_apply_default_color();
}

void console_get_info(CONSOLE_INFO *out)
{
    if (out == NULL) {
        return;
    }
    out->framebuffer = g_use_fb;
    out->fb_base = (const uint8_t *)g_fb_base;
    out->fb_width = g_use_fb ? g_fb_width : 0u;
    out->fb_height = g_use_fb ? g_fb_height : 0u;
    out->fb_pitch = g_use_fb ? g_fb_pitch : 0u;
    out->fb_format = g_use_fb ? g_fb_format : 0u;
    out->cols = console_columns();
    out->rows = console_rows();
    out->row = console_row();
    out->col = console_col();
}

size_t console_columns(void)
{
    return g_use_fb ? g_fb_cols : VGA_WIDTH;
}

size_t console_rows(void)
{
    return g_use_fb ? g_fb_rows : VGA_HEIGHT;
}

size_t console_row(void)
{
    return g_use_fb ? g_fb_row : g_vga_row;
}

size_t console_col(void)
{
    return g_use_fb ? g_fb_col : g_vga_col;
}

void console_set_cursor(size_t row, size_t col)
{
    if (g_use_fb) {
        g_fb_row = row;
        g_fb_col = col;
    } else {
        g_vga_row = row;
        g_vga_col = col;
    }
}
