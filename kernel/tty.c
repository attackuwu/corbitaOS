#include "tty.h"
#include "console.h"
#include "keyboard.h"

void tty_init(void)
{
    console_apply_default_color();
}

void tty_putc(char c)
{
    console_putc(c);
}

void tty_puts(const char *s)
{
    console_puts(s);
}

int tty_read_char(void)
{
    return kbd_read_key();
}

size_t tty_read_line(char *buf, size_t max_len)
{
    size_t len = 0u;
    size_t cur = 0u;
    CONSOLE_INFO ci;

    if (buf == NULL || max_len == 0u) {
        return 0u;
    }
    buf[0] = '\0';

    for (;;) {
        int key;
        char under = (cur < len) ? buf[cur] : ' ';
        console_draw_cursor(1, under);
        key = kbd_read_key();
        console_draw_cursor(0, under);

        if (key == '\n') {
            console_putc('\n');
            buf[len] = '\0';
            return len;
        } else if (key == KEY_CTRL_C) {
            console_puts("^C\n");
            buf[0] = '\0';
            return 0u;
        } else if (key == KEY_CTRL_L) {
            console_clear();
            buf[len] = '\0';
            return 0u;
        } else if (key == '\b') {
            if (cur > 0u) {
                size_t i;
                for (i = cur - 1u; i + 1u < len; ++i) {
                    buf[i] = buf[i + 1u];
                }
                --len;
                --cur;
                console_get_info(&ci);
                if (ci.col > 0u) {
                    console_set_cursor(ci.row, ci.col - 1u);
                }
                buf[len] = '\0';
            }
        } else if (key >= 32 && key <= 126) {
            if (len + 1u < max_len) {
                size_t i;
                for (i = len; i > cur; --i) {
                    buf[i] = buf[i - 1u];
                }
                buf[cur] = (char)key;
                ++len;
                ++cur;
                buf[len] = '\0';
                console_putc((char)key);
            }
        }
    }
}
