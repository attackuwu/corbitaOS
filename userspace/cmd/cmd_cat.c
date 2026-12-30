#include <stddef.h>
#include <stdint.h>

#include "cmd.h"
#include "console.h"
#include "fs.h"
#include "stdio.h"

void cmd_cat(const char *arg)
{
    static char buffer[4096];
    unsigned int total = 0;
    long count;

    if (arg == NULL || *arg == '\0') {
        printf("Usage: cat <file>\n");
        return;
    }
    count = fs_read(arg, buffer, sizeof(buffer), &total);
    if (count == FS_ERR_NOT_MOUNTED) {
        printf("No FAT volume mounted.\n");
        return;
    }
    if (count == FS_ERR_NOT_FOUND) {
        printf("File not found: %s\n", arg);
        return;
    }
    if (count == FS_ERR_IS_DIR) {
        printf("Is a directory: %s\n", arg);
        return;
    }
    if (count < 0) {
        printf("Read error.\n");
        return;
    }

    for (long i = 0; i < count; ++i) {
        char c = buffer[i];
        if (c == '\n' || c == '\r' || c == '\t' ||
            ((unsigned char)c >= 32u && (unsigned char)c <= 126u)) {
            con_putc(c);
        } else {
            con_putc('.');
        }
    }
    if ((unsigned long)count < total) {
        printf("\n... (truncated, %u bytes total)", total);
    }
    con_putc('\n');
}
