#ifndef ZOEOS_KEYBOARD_H
#define ZOEOS_KEYBOARD_H

#include "../lib/types.h"

void keyboard_init(void);
char keyboard_read_char(void);
void keyboard_read_line(char* buf, size_t max_len);

#endif
