#ifndef CORBITA_USER_STRING_H
#define CORBITA_USER_STRING_H

#include <stddef.h>

size_t str_length(const char *s);
int str_eq(const char *a, const char *b);
int str_starts_with(const char *s, const char *prefix);
void str_copy(char *dst, const char *src, size_t max_len);
char ascii_upper(char c);
int str_eq_ci(const char *a, const char *b);
void *memset(void *dst, int value, size_t count);
void *memcpy(void *dst, const void *src, size_t count);

#endif
