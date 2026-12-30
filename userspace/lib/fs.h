#ifndef CORBITA_USER_FS_H
#define CORBITA_USER_FS_H

#include <stddef.h>
#include <stdint.h>

#include "syscall.h"

#define FS_OK 0
#define FS_ERR_NOT_MOUNTED ((int)SYS_ERR_NOT_MOUNTED)
#define FS_ERR_NOT_FOUND ((int)SYS_ERR_NOT_FOUND)
#define FS_ERR_NOT_DIR ((int)SYS_ERR_NOT_DIR)
#define FS_ERR_IS_DIR ((int)SYS_ERR_IS_DIR)
#define FS_ERR_IO ((int)SYS_ERR_IO)
#define FS_ERR_INVALID ((int)SYS_ERR_INVALID)
#define FS_ERR_TOO_SMALL ((int)SYS_ERR_TOO_SMALL)

int fs_info(sys_fsinfo *info);
int fs_getcwd(char *buffer, size_t size);
int fs_chdir(const char *path);
int fs_list(const char *path, sys_dirent *entries, int max_entries);
long fs_read(const char *path, void *buffer, size_t max_len, unsigned int *total_size);

#endif
