#include <stddef.h>
#include <stdint.h>

#include "fs.h"
#include "syscall.h"

int fs_info(sys_fsinfo *info)
{
    if (info == 0) {
        return FS_ERR_INVALID;
    }
    return (int)syscall4(SYS_FSINFO, (long)(uintptr_t)info, 0, 0, 0);
}

int fs_getcwd(char *buffer, size_t size)
{
    if (buffer == 0) {
        return FS_ERR_INVALID;
    }
    return (int)syscall4(SYS_GETCWD, (long)(uintptr_t)buffer, (long)size, 0, 0);
}

int fs_chdir(const char *path)
{
    if (path == 0) {
        return FS_ERR_INVALID;
    }
    return (int)syscall4(SYS_CHDIR, (long)(uintptr_t)path, 0, 0, 0);
}

int fs_list(const char *path, sys_dirent *entries, int max_entries)
{
    if (entries == 0 || max_entries <= 0) {
        return FS_ERR_INVALID;
    }
    return (int)syscall4(SYS_LIST,
                         (path != 0) ? (long)(uintptr_t)path : 0,
                         (long)(uintptr_t)entries,
                         max_entries, 0);
}

long fs_read(const char *path, void *buffer, size_t max_len, unsigned int *total_size)
{
    if (path == 0 || buffer == 0 || total_size == 0) {
        return (long)FS_ERR_INVALID;
    }
    return syscall4(SYS_READ,
                    (long)(uintptr_t)path,
                    (long)(uintptr_t)buffer,
                    (long)max_len,
                    (long)(uintptr_t)total_size);
}
