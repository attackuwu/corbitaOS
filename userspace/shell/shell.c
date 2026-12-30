#include <stddef.h>
#include <stdint.h>

#include "cmd.h"
#include "console.h"
#include "fs.h"
#include "keyboard.h"
#include "shell.h"
#include "stdio.h"
#include "string.h"
#include "syscall.h"

#define SHELL_MAX_LINE 128
#define SHELL_HIST_MAX 16

static char g_hist[SHELL_HIST_MAX][SHELL_MAX_LINE];
static size_t g_hist_count;
static char g_draft[SHELL_MAX_LINE];

static void hist_push(const char *line)
{
    size_t i;

    if (line[0] == '\0') {
        return;
    }
    if (g_hist_count > 0 && str_eq(g_hist[g_hist_count - 1], line)) {
        return;
    }
    if (g_hist_count < SHELL_HIST_MAX) {
        str_copy(g_hist[g_hist_count], line, SHELL_MAX_LINE);
        ++g_hist_count;
    } else {
        for (i = 1; i < SHELL_HIST_MAX; ++i) {
            str_copy(g_hist[i - 1], g_hist[i], SHELL_MAX_LINE);
        }
        str_copy(g_hist[SHELL_HIST_MAX - 1], line, SHELL_MAX_LINE);
    }
}

static void shell_exec(const char *line)
{
    while (*line == ' ' || *line == '\t') {
        ++line;
    }
    if (*line == '\0') {
        return;
    }

    if (str_eq(line, "help")) {
        printf("Commands:\n");
        printf("  help           - show this help\n");
        printf("  clear / cls    - clear screen\n");
        printf("  echo <text>    - print text\n");
        printf("  uname          - show OS info\n");
        printf("  cpu            - show CPUID vendor, SIMD & model\n");
        printf("  fetch          - colored system fetch\n");
        printf("  fbinfo         - framebuffer geometry\n");
        printf("  ls [path]      - list directory (FAT32/FAT16)\n");
        printf("  cd <dir>       - change directory\n");
        printf("  pwd            - print working directory\n");
        printf("  cat <file>     - print file contents\n");
        printf("  fsinfo         - show mounted filesystem info\n");
        printf("  pci            - list PCI devices\n");
        printf("  virtio         - show VirtIO devices (blk/net/gpu)\n");
        printf("  mem            - show physical memory usage\n");
        printf("  lsblk          - show block backend & MBR partitions\n");
        printf("  part           - edit MBR partition entry\n");
        printf("  mkfs           - format FAT16/FAT32 volume\n");
        printf("  mkdir <dir>    - create directory\n");
        printf("  touch <file>   - create empty file\n");
        printf("  write <f> <t>  - write text to file\n");
        printf("  rm <path>      - delete file or directory\n");
        printf("  mv <old> <new> - rename entry\n");
        printf("  cp <src> <dst> - copy file (up to 16 KiB)\n");
        printf("  history        - show command history\n");
        printf("  color <name>   - white/green/cyan/red/yellow/gray\n");
        printf("  reboot         - reset machine (PS/2)\n");
        printf("  halt           - halt CPU\n");
    } else if (str_eq(line, "clear") || str_eq(line, "cls")) {
        con_clear();
    } else if (str_starts_with(line, "echo ")) {
        printf("%s\n", line + 5);
    } else if (str_eq(line, "echo")) {
        printf("\n");
    } else if (str_eq(line, "uname")) {
        printf("CorbitaOS x86_64 (UEFI freestanding kernel)\n");
    } else if (str_eq(line, "cpu")) {
        cmd_cpu();
    } else if (str_eq(line, "fetch")) {
        cmd_fetch();
    } else if (str_eq(line, "fbinfo")) {
        sys_console_info ci;
        con_get_info(&ci);
        if (ci.framebuffer) {
            printf("Base   : 0x%llx\n", (unsigned long long)(uintptr_t)ci.fb_base);
            printf("Size   : %ux%u (pitch %u, format %u)\n",
                    ci.fb_width, ci.fb_height, ci.fb_pitch, ci.fb_format);
            printf("Text   : %llu cols x %llu rows\n",
                   (unsigned long long)ci.cols, (unsigned long long)ci.rows);
        } else {
            printf("Legacy VGA text mode 80x25\n");
        }
    } else if (str_eq(line, "ls") || str_eq(line, "dir")) {
        cmd_ls(NULL);
    } else if (str_starts_with(line, "ls ")) {
        cmd_ls(line + 3);
    } else if (str_starts_with(line, "dir ")) {
        cmd_ls(line + 4);
    } else if (str_eq(line, "cd")) {
        cmd_cd("/");
    } else if (str_starts_with(line, "cd ")) {
        cmd_cd(line + 3);
    } else if (str_eq(line, "pwd")) {
        char cwd[SYS_MAX_PATH];
        if (fs_getcwd(cwd, sizeof(cwd)) != 0) {
            str_copy(cwd, "/", sizeof(cwd));
        }
        printf("%s\n", cwd);
    } else if (str_eq(line, "cat")) {
        cmd_cat(NULL);
    } else if (str_starts_with(line, "cat ")) {
        cmd_cat(line + 4);
    } else if (str_eq(line, "fsinfo")) {
        cmd_fsinfo();
    } else if (str_eq(line, "pci")) {
        cmd_pci();
    } else if (str_eq(line, "virtio")) {
        cmd_virtio();
    } else if (str_eq(line, "mem")) {
        cmd_mem();
    } else if (str_eq(line, "lsblk")) {
        cmd_lsblk();
    } else if (str_eq(line, "part")) {
        cmd_part(NULL);
    } else if (str_starts_with(line, "part ")) {
        cmd_part(line + 5);
    } else if (str_eq(line, "mkfs")) {
        cmd_mkfs(NULL);
    } else if (str_starts_with(line, "mkfs ")) {
        cmd_mkfs(line + 5);
    } else if (str_eq(line, "mkdir")) {
        cmd_mkdir(NULL);
    } else if (str_starts_with(line, "mkdir ")) {
        cmd_mkdir(line + 6);
    } else if (str_eq(line, "touch")) {
        cmd_touch(NULL);
    } else if (str_starts_with(line, "touch ")) {
        cmd_touch(line + 6);
    } else if (str_eq(line, "write")) {
        cmd_write(NULL);
    } else if (str_starts_with(line, "write ")) {
        cmd_write(line + 6);
    } else if (str_eq(line, "rm")) {
        cmd_rm(NULL);
    } else if (str_starts_with(line, "rm ")) {
        cmd_rm(line + 3);
    } else if (str_eq(line, "mv")) {
        cmd_mv(NULL);
    } else if (str_starts_with(line, "mv ")) {
        cmd_mv(line + 3);
    } else if (str_eq(line, "cp")) {
        cmd_cp(NULL);
    } else if (str_starts_with(line, "cp ")) {
        cmd_cp(line + 3);
    } else if (str_eq(line, "history")) {
        for (size_t i = 0; i < g_hist_count; ++i) {
            printf("  %2zu  %s\n", i + 1, g_hist[i]);
        }
    } else if (str_starts_with(line, "color ")) {
        const char *c = line + 6;
        if (str_eq(c, "white")) {
            con_set_default_color(255u, 255u, 255u, 0x0Fu);
        } else if (str_eq(c, "green")) {
            con_set_default_color(90u, 255u, 120u, 0x0Au);
        } else if (str_eq(c, "cyan")) {
            con_set_default_color(80u, 230u, 255u, 0x0Bu);
        } else if (str_eq(c, "red")) {
            con_set_default_color(255u, 85u, 85u, 0x0Cu);
        } else if (str_eq(c, "yellow")) {
            con_set_default_color(255u, 225u, 90u, 0x0Eu);
        } else if (str_eq(c, "gray")) {
            con_set_default_color(180u, 180u, 180u, 0x07u);
        } else {
            printf("Unknown color: %s\n", c);
        }
    } else if (str_eq(line, "reboot")) {
        printf("Rebooting...\n");
        sys_reboot();
    } else if (str_eq(line, "halt") || str_eq(line, "poweroff")) {
        printf("System halted.\n");
        sys_halt();
    } else {
        printf("Unknown command: %s (type 'help')\n", line);
    }
}

static void shell_print_prompt(void)
{
    con_set_color(255u, 85u, 85u, 0x0Cu);
    printf("corbita");
    con_set_color(180u, 180u, 180u, 0x07u);
    {
        char cwd[SYS_MAX_PATH];
        if (fs_getcwd(cwd, sizeof(cwd)) != 0) {
            str_copy(cwd, "/", sizeof(cwd));
        }
        printf(":%s", cwd);
    }
    con_set_color(255u, 85u, 85u, 0x0Cu);
    printf("> ");
    con_apply_default_color();
}

static void shell_redraw_line(const char *buf, size_t len, size_t cur,
                              size_t prompt_row, size_t prompt_col,
                              size_t *prev_len)
{
    size_t i;
    size_t clear_to = (*prev_len > len) ? *prev_len : len;
    size_t cols = con_columns();

    con_set_cursor(prompt_row, prompt_col);

    for (i = 0; i < len; ++i) {
        con_putc(buf[i]);
    }
    for (i = len; i < clear_to; ++i) {
        con_putc(' ');
    }

    /* Точное позиционирование курсора (безопасно при переносе в одной строке) */
    {
        size_t total = prompt_col + cur;
        size_t r = prompt_row + total / cols;
        size_t c = total % cols;
        size_t rows = con_rows();
        size_t max_r = (rows > 0u) ? rows - 1u : 0u;
        con_set_cursor((r <= max_r) ? r : max_r, c);
    }
    *prev_len = len;
}

void shell_main(void)
{
    char line[SHELL_MAX_LINE];

    printf("\nType 'help' for commands (Up/Down history, Left/Right cursor, Ctrl+L clear).\n\n");

    for (;;) {
        size_t len = 0;
        size_t cur = 0;
        size_t prev_len = 0;
        size_t hist_pos = g_hist_count;
        size_t prompt_row;
        size_t prompt_col;

        line[0] = '\0';
        g_draft[0] = '\0';

        shell_print_prompt();
        prompt_row = con_row();
        prompt_col = con_col();

        for (;;) {
            int key;
            char under = (cur < len) ? line[cur] : ' ';

            con_draw_cursor(1, under);
            key = kbd_read_key();
            con_draw_cursor(0, under);

            if (key == '\n') {
                /* Переход в конец строки перед переводом строки */
                shell_redraw_line(line, len, len, prompt_row, prompt_col, &prev_len);
                con_putc('\n');
                line[len] = '\0';
                hist_push(line);
                shell_exec(line);
                break;
            } else if (key == KEY_CTRL_L) {
                con_clear();
                shell_print_prompt();
                prompt_row = con_row();
                prompt_col = con_col();
                prev_len = 0;
                shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
            } else if (key == KEY_CTRL_C) {
                shell_redraw_line(line, len, len, prompt_row, prompt_col, &prev_len);
                printf("^C\n");
                break;
            } else if (key == '\b') {
                if (cur > 0) {
                    size_t i;
                    for (i = cur - 1; i + 1 < len; ++i) {
                        line[i] = line[i + 1];
                    }
                    --len;
                    --cur;
                    line[len] = '\0';
                    shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
                }
            } else if (key == KEY_DELETE) {
                if (cur < len) {
                    size_t i;
                    for (i = cur; i + 1 < len; ++i) {
                        line[i] = line[i + 1];
                    }
                    --len;
                    line[len] = '\0';
                    shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
                }
            } else if (key == KEY_LEFT) {
                if (cur > 0) {
                    --cur;
                    shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
                }
            } else if (key == KEY_RIGHT) {
                if (cur < len) {
                    ++cur;
                    shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
                }
            } else if (key == KEY_HOME) {
                cur = 0;
                shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
            } else if (key == KEY_END) {
                cur = len;
                shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
            } else if (key == KEY_UP) {
                if (g_hist_count > 0 && hist_pos > 0) {
                    if (hist_pos == g_hist_count) {
                        str_copy(g_draft, line, SHELL_MAX_LINE);
                    }
                    --hist_pos;
                    str_copy(line, g_hist[hist_pos], SHELL_MAX_LINE);
                    len = str_length(line);
                    cur = len;
                    shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
                }
            } else if (key == KEY_DOWN) {
                if (hist_pos < g_hist_count) {
                    ++hist_pos;
                    if (hist_pos == g_hist_count) {
                        str_copy(line, g_draft, SHELL_MAX_LINE);
                    } else {
                        str_copy(line, g_hist[hist_pos], SHELL_MAX_LINE);
                    }
                    len = str_length(line);
                    cur = len;
                    shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
                }
            } else if (key >= 32 && key <= 126) {
                size_t cols = con_columns();
                if (len + 1 < SHELL_MAX_LINE && (prompt_col + len + 1) < cols) {
                    size_t i;
                    for (i = len; i > cur; --i) {
                        line[i] = line[i - 1];
                    }
                    line[cur] = (char)key;
                    ++len;
                    ++cur;
                    line[len] = '\0';
                    shell_redraw_line(line, len, cur, prompt_row, prompt_col, &prev_len);
                }
            }
        }
    }
}
