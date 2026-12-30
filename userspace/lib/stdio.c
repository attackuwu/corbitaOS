#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "console.h"
#include "stdio.h"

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

static void stdio_write_n(const char *s, size_t length)
{
    size_t i;

    for (i = 0; i < length; ++i) {
        con_putc(s[i]);
    }
}

/* ------------------------------------------------------------------------- */
/* kprintf                                                                   */
/* ------------------------------------------------------------------------- */

static void emit_repeat(char c, int count)
{
    while (count-- > 0) {
        con_putc(c);
    }
}

static void emit_padded(const char *s, size_t length, int width, int left)
{
    size_t pad;

    pad = (width > 0 && (size_t)width > length) ? (size_t)width - length : 0;

    if (!left) {
        emit_repeat(' ', (int)pad);
    }
    stdio_write_n(s, length);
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
        stdio_write_n(prefix, (size_t)prefix_length);
    }
    emit_repeat('0', zero_count);
    while (digit_count > 0) {
        con_putc(digits[--digit_count]);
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
            con_putc(*format++);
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
            con_putc('%');
            break;
        }

        spec = *format++;
        switch (spec) {
        case '%':
            con_putc('%');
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
            con_putc('%');
            con_putc(spec);
            break;
        }
    }
}

/*
 * printf supports:
 *   %c %s %% %d %i %u %o %x %X %p
 * Flags: '-', '+', ' ', '0', '#'
 * Width and precision (including '*' for both)
 * Length modifiers: hh, h, l, ll, z
 */
int putchar(int c)
{
    con_putc((char)c);
    return (unsigned char)c;
}

int puts(const char *s)
{
    if (s == 0) {
        s = "(null)";
    }
    con_puts(s);
    putchar('\n');
    return 0;
}

int printf(const char *format, ...)
{
    va_list ap;

    if (format == NULL) {
        return 0;
    }

    va_start(ap, format);
    kprintf_format(&ap, format);
    va_end(ap);
    return 0;
}
