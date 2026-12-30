#include "cmd.h"
#include "fs.h"
#include "stdio.h"

void cmd_cd(const char *arg)
{
    int rc = fs_chdir(arg);

    if (rc == FS_ERR_NOT_MOUNTED) {
        printf("No FAT volume mounted.\n");
    } else if (rc == FS_ERR_NOT_FOUND) {
        printf("Directory not found: %s\n", arg);
    } else if (rc == FS_ERR_NOT_DIR) {
        printf("Not a directory: %s\n", arg);
    } else if (rc != FS_OK) {
        printf("cd failed (error %d)\n", rc);
    }
}
