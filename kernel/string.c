#include "string.h"

size_t str_length(const char *s)
{
    size_t length;

    length = 0;
    while (s[length] != '\0') {
        ++length;
    }
    return length;
}

int str_eq(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (*a != *b) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == *b;
}

int str_starts_with(const char *s, const char *prefix)
{
    while (*prefix != '\0') {
        if (*s++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

void str_copy(char *dst, const char *src, size_t max_len)
{
    size_t i = 0;
    if (max_len == 0) {
        return;
    }
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

char ascii_upper(char c)
{
    if (c >= 'a' && c <= 'z') {
        return (char)(c - 'a' + 'A');
    }
    return c;
}

int str_eq_ci(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (ascii_upper(*a) != ascii_upper(*b)) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == *b;
}

void *memset(void *dst, int value, size_t count)
{
    unsigned char *p = (unsigned char *)dst;
    size_t i;

    for (i = 0; i < count; ++i) {
        p[i] = (unsigned char)value;
    }
    return dst;
}

void *memcpy(void *dst, const void *src, size_t count)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;
    size_t i;

    for (i = 0; i < count; ++i) {
        d[i] = s[i];
    }
    return dst;
}
