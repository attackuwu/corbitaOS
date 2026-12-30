#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "bootinfo.h"
#include "font8x16.h"

/*
 * CorbitaOS kernel: display console and kprintf.
 *
 * If the loader supplies a GOP framebuffer through CORBITA_BOOT_INFO, text is
 * rendered there using an 8x16 font scaled to 16x32 cells. Otherwise the
 * console falls back to the legacy VGA text buffer (80x25, CP437).
 */

#define VGA_WIDTH 80u
#define VGA_HEIGHT 25u
#define VGA_TAB_WIDTH 4u
#define VGA_ATTRIBUTE 0x07u /* light gray on black */
#define VGA_MEMORY ((volatile uint16_t *)(uintptr_t)0xB8000u)

#define FB_FONT_WIDTH 8u
#define FB_FONT_HEIGHT 16u
#define FB_FONT_SCALE 2u
#define FB_CELL_WIDTH (FB_FONT_WIDTH * FB_FONT_SCALE)
#define FB_CELL_HEIGHT (FB_FONT_HEIGHT * FB_FONT_SCALE)

#define KPRINTF_MAX_WIDTH 1024

enum kprintf_flags {
    KPRINTF_LEFT  = 1u << 0,
    KPRINTF_PLUS  = 1u << 1,
    KPRINTF_SPACE = 1u << 2,
    KPRINTF_ZERO  = 1u << 3,
    KPRINTF_ALT   = 1u << 4
};

enum kprintf_length {
    KPRINTF_LEN_NONE,
    KPRINTF_LEN_HH,
    KPRINTF_LEN_H,
    KPRINTF_LEN_L,
    KPRINTF_LEN_LL,
    KPRINTF_LEN_Z
};

/* VGA text-mode state. */
static size_t g_vga_row;
static size_t g_vga_col;
static uint8_t g_vga_attribute = VGA_ATTRIBUTE;

/* Framebuffer state. */
static int g_use_fb;
static uint8_t *g_fb_base;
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

/* ------------------------------------------------------------------------- */
/* Legacy VGA text mode                                                      */
/* ------------------------------------------------------------------------- */

static inline uint16_t vga_entry(char c, uint8_t attribute)
{
    return (uint16_t)(uint8_t)c | ((uint16_t)attribute << 8);
}

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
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
/* GOP framebuffer                                                           */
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

    g_fb_base = (uint8_t *)(uintptr_t)info->FrameBufferBase;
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

static inline volatile uint32_t *fb_row_pointer(uint32_t y)
{
    return (volatile uint32_t *)(g_fb_base + (size_t)y * g_fb_pitch);
}

static void fb_fill(uint32_t x, uint32_t y, uint32_t width, uint32_t height,
                    uint32_t color)
{
    uint32_t yy;
    uint32_t xx;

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
/* Unified console API                                                       */
/* ------------------------------------------------------------------------- */

void console_init(const CORBITA_BOOT_INFO *info)
{
    g_use_fb = 0;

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

void console_clear(void)
{
    if (g_use_fb) {
        fb_clear();
    } else {
        vga_clear();
    }
}

void console_putc(char c)
{
    if (g_use_fb) {
        fb_putc(c);
    } else {
        vga_putc(c);
    }
}

void console_puts(const char *s)
{
    if (g_use_fb) {
        fb_puts(s);
    } else {
        vga_puts(s);
    }
}

static void console_write_n(const char *s, size_t length)
{
    size_t i;

    for (i = 0; i < length; ++i) {
        console_putc(s[i]);
    }
}

/* ------------------------------------------------------------------------- */
/* kprintf                                                                   */
/* ------------------------------------------------------------------------- */

static void emit_repeat(char c, int count)
{
    while (count-- > 0) {
        console_putc(c);
    }
}

static void emit_padded(const char *s, size_t length, int width, int left)
{
    size_t pad;

    pad = (width > 0 && (size_t)width > length) ? (size_t)width - length : 0;

    if (!left) {
        emit_repeat(' ', (int)pad);
    }
    console_write_n(s, length);
    if (left) {
        emit_repeat(' ', (int)pad);
    }
}

static size_t str_length(const char *s)
{
    size_t length;

    length = 0;
    while (s[length] != '\0') {
        ++length;
    }
    return length;
}

static void emit_number(uint64_t value, unsigned int base, int uppercase,
                        const char *prefix, unsigned int flags, int width,
                        int precision)
{
    static const char lower_digits[] = "0123456789abcdef";
    static const char upper_digits[] = "0123456789ABCDEF";
    const char *digit_chars;
    char digits[32];
    int digit_count;
    int prefix_length;
    int zero_count;
    int space_count;
    int total_width;

    digit_chars = uppercase ? upper_digits : lower_digits;
    digit_count = 0;

    if (value == 0) {
        if (precision != 0) {
            digits[digit_count++] = '0';
        }
    } else {
        while (value != 0) {
            digits[digit_count++] = digit_chars[value % base];
            value /= base;
        }
    }

    /*
     * For %#o, make sure the first printed digit is '0' without adding a
     * second one when the digits or precision already start with zero.
     */
    if (base == 8u && (flags & KPRINTF_ALT) != 0u) {
        if (digit_count == 0) {
            digits[digit_count++] = '0';
        } else if (precision <= digit_count && digits[digit_count - 1] != '0') {
            prefix = "0";
        }
    }

    prefix_length = (prefix != NULL) ? (int)str_length(prefix) : 0;
    zero_count = (precision > digit_count) ? precision - digit_count : 0;
    space_count = 0;
    total_width = prefix_length + zero_count + digit_count;

    if (width > total_width) {
        int padding;

        padding = width - total_width;
        if ((flags & KPRINTF_ZERO) != 0u &&
            (flags & KPRINTF_LEFT) == 0u &&
            precision < 0) {
            zero_count += padding;
        } else {
            space_count = padding;
        }
    }

    if ((flags & KPRINTF_LEFT) == 0u) {
        emit_repeat(' ', space_count);
    }
    if (prefix != NULL) {
        console_write_n(prefix, (size_t)prefix_length);
    }
    emit_repeat('0', zero_count);
    while (digit_count > 0) {
        console_putc(digits[--digit_count]);
    }
    if ((flags & KPRINTF_LEFT) != 0u) {
        emit_repeat(' ', space_count);
    }
}

static uint64_t read_unsigned(va_list *ap, enum kprintf_length length)
{
    switch (length) {
    case KPRINTF_LEN_HH:
        return (uint64_t)(unsigned char)va_arg(*ap, unsigned int);
    case KPRINTF_LEN_H:
        return (uint64_t)(unsigned short)va_arg(*ap, unsigned int);
    case KPRINTF_LEN_L:
        return (uint64_t)va_arg(*ap, unsigned long);
    case KPRINTF_LEN_LL:
        return (uint64_t)va_arg(*ap, unsigned long long);
    case KPRINTF_LEN_Z:
        return (uint64_t)va_arg(*ap, size_t);
    case KPRINTF_LEN_NONE:
    default:
        return (uint64_t)va_arg(*ap, unsigned int);
    }
}

static int64_t read_signed(va_list *ap, enum kprintf_length length)
{
    switch (length) {
    case KPRINTF_LEN_HH:
        return (int64_t)(signed char)va_arg(*ap, int);
    case KPRINTF_LEN_H:
        return (int64_t)(short)va_arg(*ap, int);
    case KPRINTF_LEN_L:
        return (int64_t)va_arg(*ap, long);
    case KPRINTF_LEN_LL:
        return (int64_t)va_arg(*ap, long long);
    case KPRINTF_LEN_Z:
        return (int64_t)va_arg(*ap, ptrdiff_t);
    case KPRINTF_LEN_NONE:
    default:
        return (int64_t)va_arg(*ap, int);
    }
}

static int parse_number(const char **format)
{
    int value;

    value = 0;
    while (**format >= '0' && **format <= '9') {
        if (value < KPRINTF_MAX_WIDTH) {
            value = value * 10 + (**format - '0');
            if (value > KPRINTF_MAX_WIDTH) {
                value = KPRINTF_MAX_WIDTH;
            }
        }
        ++(*format);
    }
    return value;
}

static void kprintf_format(va_list *ap, const char *format)
{
    while (*format != '\0') {
        unsigned int flags;
        int width;
        int precision;
        enum kprintf_length length;
        char spec;

        if (*format != '%') {
            console_putc(*format++);
            continue;
        }

        ++format;

        flags = 0;
        for (;;) {
            if (*format == '-') {
                flags |= KPRINTF_LEFT;
            } else if (*format == '+') {
                flags |= KPRINTF_PLUS;
            } else if (*format == ' ') {
                flags |= KPRINTF_SPACE;
            } else if (*format == '0') {
                flags |= KPRINTF_ZERO;
            } else if (*format == '#') {
                flags |= KPRINTF_ALT;
            } else {
                break;
            }
            ++format;
        }

        width = 0;
        if (*format == '*') {
            width = va_arg(*ap, int);
            if (width < 0) {
                flags |= KPRINTF_LEFT;
                width = (width < -KPRINTF_MAX_WIDTH) ? KPRINTF_MAX_WIDTH : -width;
            } else if (width > KPRINTF_MAX_WIDTH) {
                width = KPRINTF_MAX_WIDTH;
            }
            ++format;
        } else {
            width = parse_number(&format);
        }

        precision = -1;
        if (*format == '.') {
            ++format;
            if (*format == '*') {
                precision = va_arg(*ap, int);
                if (precision < 0) {
                    precision = -1;
                } else if (precision > KPRINTF_MAX_WIDTH) {
                    precision = KPRINTF_MAX_WIDTH;
                }
                ++format;
            } else {
                precision = parse_number(&format);
            }
        }

        length = KPRINTF_LEN_NONE;
        if (*format == 'h') {
            ++format;
            if (*format == 'h') {
                length = KPRINTF_LEN_HH;
                ++format;
            } else {
                length = KPRINTF_LEN_H;
            }
        } else if (*format == 'l') {
            ++format;
            if (*format == 'l') {
                length = KPRINTF_LEN_LL;
                ++format;
            } else {
                length = KPRINTF_LEN_L;
            }
        } else if (*format == 'z') {
            length = KPRINTF_LEN_Z;
            ++format;
        }

        if (*format == '\0') {
            console_putc('%');
            break;
        }

        spec = *format++;
        switch (spec) {
        case '%':
            console_putc('%');
            break;

        case 'c': {
            char c;

            c = (char)va_arg(*ap, int);
            emit_padded(&c, 1, width, (flags & KPRINTF_LEFT) != 0u);
            break;
        }

        case 's': {
            const char *s;
            size_t length_s;
            size_t limit;

            s = va_arg(*ap, const char *);
            if (s == NULL) {
                s = "(null)";
            }

            limit = (precision >= 0) ? (size_t)precision : (size_t)-1;
            length_s = 0;
            while (s[length_s] != '\0' && length_s < limit) {
                ++length_s;
            }

            emit_padded(s, length_s, width, (flags & KPRINTF_LEFT) != 0u);
            break;
        }

        case 'd':
        case 'i': {
            int64_t signed_value;
            uint64_t magnitude;
            const char *prefix;

            signed_value = read_signed(ap, length);
            if (signed_value < 0) {
                magnitude = (uint64_t)(-(signed_value + 1)) + 1ULL;
                prefix = "-";
            } else {
                magnitude = (uint64_t)signed_value;
                if ((flags & KPRINTF_PLUS) != 0u) {
                    prefix = "+";
                } else if ((flags & KPRINTF_SPACE) != 0u) {
                    prefix = " ";
                } else {
                    prefix = NULL;
                }
            }

            emit_number(magnitude, 10u, 0, prefix, flags, width, precision);
            break;
        }

        case 'u': {
            uint64_t value;

            value = read_unsigned(ap, length);
            emit_number(value, 10u, 0, NULL, flags & ~KPRINTF_ALT, width, precision);
            break;
        }

        case 'x':
        case 'X': {
            uint64_t value;
            int uppercase;
            const char *prefix;

            value = read_unsigned(ap, length);
            uppercase = (spec == 'X');
            prefix = NULL;
            if ((flags & KPRINTF_ALT) != 0u && value != 0) {
                prefix = uppercase ? "0X" : "0x";
            }

            emit_number(value, 16u, uppercase, prefix, flags, width, precision);
            break;
        }

        case 'o': {
            uint64_t value;

            value = read_unsigned(ap, length);
            emit_number(value, 8u, 0, NULL, flags, width, precision);
            break;
        }

        case 'p': {
            uint64_t value;
            unsigned int pointer_flags;
            int pointer_width;

            value = (uint64_t)(uintptr_t)va_arg(*ap, void *);
            pointer_flags = (flags & (KPRINTF_LEFT | KPRINTF_ZERO)) | KPRINTF_ZERO;
            pointer_width = (width > 18) ? width : 18;
            emit_number(value, 16u, 0, "0x", pointer_flags, pointer_width, -1);
            break;
        }

        default:
            console_putc('%');
            console_putc(spec);
            break;
        }
    }
}

/*
 * kprintf supports:
 *   %c %s %% %d %i %u %o %x %X %p
 * Flags: '-', '+', ' ', '0', '#'
 * Width and precision (including '*' for both)
 * Length modifiers: hh, h, l, ll, z
 */
void kprintf(const char *format, ...)
{
    va_list ap;

    if (format == NULL) {
        return;
    }

    va_start(ap, format);
    kprintf_format(&ap, format);
    va_end(ap);
}

/* ------------------------------------------------------------------------- */
/* Kernel entry                                                              */
/* ------------------------------------------------------------------------- */

#if defined(__GNUC__) || defined(__clang__)
#define CORBITA_ENTRY __attribute__((section(".text.entry"), noreturn))
#else
#define CORBITA_ENTRY
#endif

CORBITA_ENTRY void kmain(const CORBITA_BOOT_INFO *boot_info)
{
    console_init(boot_info);

    kprintf("CorbitaOS kernel\n");
    kprintf("----------------\n");

    if (boot_info != NULL && boot_info->Magic == CORBITA_BOOTINFO_MAGIC) {
        if (g_use_fb) {
            kprintf("Display : framebuffer %ux%u, format %u\n",
                    g_fb_width, g_fb_height, g_fb_format);
        } else {
            kprintf("Display : VGA text mode (framebuffer unavailable)\n");
        }
        kprintf("Entry   : 0x%llx\n", boot_info->KernelEntry);
        kprintf("Stack   : 0x%llx\n", boot_info->StackTop);
    } else {
        kprintf("Display : VGA text mode (no valid boot info)\n");
    }

    kprintf("\n");
    kprintf("kprintf: %s %c %d %u %x %X %p %%\n",
            "ok", '!', -42, 42u, 0xBEEFu, 0xBEEFu, (void *)(uintptr_t)0x100000u);
    kprintf("width:   [%8d] [%-8d] [%08x] [%#x] [%.4d]\n",
            123, 123, 0x2Au, 0x2Au, 7);
    kprintf("64-bit:  %lld 0x%llx %zu\n",
            -1234567890123LL, 0x123456789ABCDEF0ULL, (size_t)64);

    __asm__ volatile("cli");
    for (;;) {
        __asm__ volatile("hlt");
    }
}
