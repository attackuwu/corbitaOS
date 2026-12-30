#include "keyboard.h"
#include "io.h"

static const char g_scancode_lower[128] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,'\\','z','x','c','v','b','n','m',',','.','/',0,
    '*',0,' ',0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'-',0,0,0,'+',
    0,0,0,0,0,0,0,0,0,0,0
};

static const char g_scancode_upper[128] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,'A','S','D','F','G','H','J','K','L',':','"','~',
    0,'|','Z','X','C','V','B','N','M','<','>','?',0,
    '*',0,' ',0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,'-',0,0,0,'+',
    0,0,0,0,0,0,0,0,0,0,0
};

static int g_kbd_shift;
static int g_kbd_ctrl;
static int g_kbd_caps;
static int g_kbd_ext;

int kbd_read_key(void)
{
    for (;;) {
        uint8_t status;
        uint8_t sc;
        int released;

        status = inb(0x64u);
        if ((status & 0x01u) == 0u) {
            __asm__ volatile("pause");
            continue;
        }
        /* Пропускаем данные мыши (бит AUX 5), если они есть */
        if ((status & 0x20u) != 0u) {
            (void)inb(0x60u);
            continue;
        }

        sc = inb(0x60u);
        if (sc == 0xE0u) {
            g_kbd_ext = 1;
            continue;
        }
        if (sc == 0xE1u) {
            continue;
        }

        released = (sc & 0x80u) != 0u;
        sc &= 0x7Fu;

        if (g_kbd_ext) {
            g_kbd_ext = 0;
            if (released) {
                continue;
            }
            switch (sc) {
            case 0x4Bu: return KEY_LEFT;
            case 0x4Du: return KEY_RIGHT;
            case 0x48u: return KEY_UP;
            case 0x50u: return KEY_DOWN;
            case 0x47u: return KEY_HOME;
            case 0x4Fu: return KEY_END;
            case 0x53u: return KEY_DELETE;
            default:    continue;
            }
        }

        if (sc == 0x2Au || sc == 0x36u) {
            g_kbd_shift = !released;
            continue;
        }
        if (sc == 0x1Du) {
            g_kbd_ctrl = !released;
            continue;
        }
        if (sc == 0x3Au) {
            if (!released) {
                g_kbd_caps = !g_kbd_caps;
            }
            continue;
        }

        if (released) {
            continue;
        }

        if (g_kbd_ctrl) {
            if (sc == 0x26u) { /* Ctrl+L */
                return KEY_CTRL_L;
            }
            if (sc == 0x2Eu) { /* Ctrl+C */
                return KEY_CTRL_C;
            }
        }

        {
            char c = g_kbd_shift ? g_scancode_upper[sc] : g_scancode_lower[sc];
            if (g_kbd_caps) {
                if (c >= 'a' && c <= 'z') {
                    c = (char)(c - 'a' + 'A');
                } else if (c >= 'A' && c <= 'Z') {
                    c = (char)(c - 'A' + 'a');
                }
            }
            if (c != 0) {
                return (unsigned char)c;
            }
        }
    }
}
