#include <stddef.h>
#include <stdint.h>

#include "cmd.h"
#include "stdio.h"
#include "string.h"
#include "syscall.h"

static void split_two(const char *arg, char *a, size_t alen, const char **rest)
{
    size_t i = 0u;
    while (*arg == ' ' || *arg == '\t') ++arg;
    while (*arg != '\0' && *arg != ' ' && *arg != '\t' && i + 1u < alen) {
        a[i++] = *arg++;
    }
    a[i] = '\0';
    while (*arg == ' ' || *arg == '\t') ++arg;
    *rest = arg;
}

void cmd_mkdir(const char *arg)
{
    if (arg == NULL || *arg == '\0') {
        printf("Usage: mkdir <dir>\n");
        return;
    }
    if (syscall4(SYS_MKDIR, (long)(uintptr_t)arg, 0, 0, 0) == 0) {
        printf("Created dir: %s\n", arg);
    } else {
        printf("mkdir failed: %s\n", arg);
    }
}

void cmd_touch(const char *arg)
{
    if (arg == NULL || *arg == '\0') {
        printf("Usage: touch <file>\n");
        return;
    }
    if (syscall4(SYS_WRITE_FILE, (long)(uintptr_t)arg, 0, 0, 0) >= 0) {
        printf("Touched: %s\n", arg);
    } else {
        printf("touch failed: %s\n", arg);
    }
}

void cmd_write(const char *arg)
{
    char path[SYS_MAX_PATH];
    const char *text = "";
    size_t len;

    if (arg == NULL || *arg == '\0') {
        printf("Usage: write <file> <text>\n");
        return;
    }
    split_two(arg, path, sizeof(path), &text);
    len = str_length(text);
    if (syscall4(SYS_WRITE_FILE, (long)(uintptr_t)path, (long)(uintptr_t)text, (long)len, 0) >= 0) {
        printf("Wrote %zu bytes to %s\n", len, path);
    } else {
        printf("write failed: %s\n", path);
    }
}

void cmd_rm(const char *arg)
{
    if (arg == NULL || *arg == '\0') {
        printf("Usage: rm <path>\n");
        return;
    }
    if (syscall4(SYS_REMOVE, (long)(uintptr_t)arg, 0, 0, 0) == 0) {
        printf("Removed: %s\n", arg);
    } else {
        printf("rm failed: %s\n", arg);
    }
}

void cmd_mv(const char *arg)
{
    char old_p[SYS_MAX_PATH];
    const char *new_p = "";

    if (arg == NULL || *arg == '\0') {
        printf("Usage: mv <old> <new_name>\n");
        return;
    }
    split_two(arg, old_p, sizeof(old_p), &new_p);
    if (*new_p == '\0') {
        printf("Usage: mv <old> <new_name>\n");
        return;
    }
    if (syscall4(SYS_RENAME, (long)(uintptr_t)old_p, (long)(uintptr_t)new_p, 0, 0) == 0) {
        printf("Renamed %s -> %s\n", old_p, new_p);
    } else {
        printf("mv failed\n");
    }
}

void cmd_cp(const char *arg)
{
    char src[SYS_MAX_PATH];
    const char *dst = "";
    static uint8_t buf[16384];
    uint32_t total = 0u;
    long n;

    if (arg == NULL || *arg == '\0') {
        printf("Usage: cp <src> <dst>\n");
        return;
    }
    split_two(arg, src, sizeof(src), &dst);
    if (*dst == '\0') {
        printf("Usage: cp <src> <dst>\n");
        return;
    }
    n = syscall4(SYS_READ, (long)(uintptr_t)src, (long)(uintptr_t)buf, (long)sizeof(buf), (long)(uintptr_t)&total);
    if (n < 0) {
        printf("cp: read failed: %s\n", src);
        return;
    }
    if (syscall4(SYS_WRITE_FILE, (long)(uintptr_t)dst, (long)(uintptr_t)buf, n, 0) >= 0) {
        printf("Copied %ld bytes: %s -> %s\n", n, src, dst);
    } else {
        printf("cp: write failed: %s\n", dst);
    }
}
