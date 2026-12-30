#include <stddef.h>
#include <stdint.h>

#include "cmd.h"
#include "console.h"
#include "fs.h"
#include "stdio.h"

void cmd_ls(const char *arg)
{
    sys_dirent entries[32];
    const char *path;
    int count;
    int i;

    path = (arg != NULL && *arg != '\0') ? arg : NULL;
    count = fs_list(path, entries, 32);
    if (count == FS_ERR_NOT_MOUNTED) {
        printf("No FAT volume mounted.\n");
        return;
    }
    if (count == FS_ERR_NOT_FOUND) {
        printf("Not found: %s\n", arg);
        return;
    }
    if (count < 0) {
        printf("Error reading directory.\n");
        return;
    }
    for (i = 0; i < count; ++i) {
        if ((entries[i].attr & 0x10u) != 0u) {
            con_set_color(80u, 220u, 255u, 0x0Bu);
            printf("  <DIR>     %s/\n", entries[i].name);
            con_apply_default_color();
        } else {
            printf("  %8u  %s\n", (unsigned int)entries[i].size, entries[i].name);
        }
    }
}
