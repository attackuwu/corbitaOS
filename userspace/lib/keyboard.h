#ifndef CORBITA_USER_KEYBOARD_H
#define CORBITA_USER_KEYBOARD_H

enum key_code {
    KEY_NONE = 0,
    KEY_LEFT = 256,
    KEY_RIGHT,
    KEY_UP,
    KEY_DOWN,
    KEY_HOME,
    KEY_END,
    KEY_DELETE,
    KEY_CTRL_L,
    KEY_CTRL_C
};

int kbd_read_key(void);

#endif
