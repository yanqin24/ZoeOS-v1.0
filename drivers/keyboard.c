#include "keyboard.h"
#include "ports.h"
#include "screen.h"

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

static bool shift_pressed = false;

/* Scancode set 1 — unshifted */
static const char scancode_ascii[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
    'a','s','d','f','g','h','j','k','l',';','\'','`',  0, '\\',
    'z','x','c','v','b','n','m',',','.','/',  0, '*',  0, ' ',
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

/* Scancode set 1 — shifted */
static const char scancode_ascii_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+', '\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n', 0,
    'A','S','D','F','G','H','J','K','L',':','"','~',  0, '|',
    'Z','X','C','V','B','N','M','<','>','?',  0, '*',  0, ' ',
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

void keyboard_init(void) {
    shift_pressed = false;
}

static char scancode_to_ascii(uint8_t sc) {
    if (sc & 0x80) {
        /* key release */
        uint8_t code = sc & 0x7f;
        if (code == 0x2a || code == 0x36)
            shift_pressed = false;
        return 0;
    }

    if (sc == 0x2a || sc == 0x36) {
        shift_pressed = true;
        return 0;
    }

    if (sc >= 128) return 0;

    if (shift_pressed)
        return scancode_ascii_shift[sc];
    return scancode_ascii[sc];
}

char keyboard_read_char(void) {
    for (;;) {
        uint8_t status = port_byte_in(KEYBOARD_STATUS_PORT);
        if (status & 0x01) {
            uint8_t sc = port_byte_in(KEYBOARD_DATA_PORT);
            char c = scancode_to_ascii(sc);
            if (c) return c;
        }
    }
}

void keyboard_read_line(char* buf, size_t max_len) {
    size_t len = 0;
    if (max_len == 0) return;

    for (;;) {
        char c = keyboard_read_char();

        if (c == '\n' || c == '\r') {
            kprint_char('\n');
            buf[len] = '\0';
            return;
        }

        if (c == '\b') {
            if (len > 0) {
                len--;
                kprint_char('\b');
            }
            continue;
        }

        /* ignore non-printable control chars except the ones above */
        if (c < 32 || c > 126) continue;

        if (len + 1 < max_len) {
            buf[len++] = c;
            kprint_char(c);
        }
    }
}
