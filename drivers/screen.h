#ifndef ZOEOS_SCREEN_H
#define ZOEOS_SCREEN_H

#include "../lib/types.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define WHITE_ON_BLACK 0x0f
#define GREEN_ON_BLACK 0x0a
#define RED_ON_BLACK   0x0c
#define CYAN_ON_BLACK  0x0b
#define YELLOW_ON_BLACK 0x0e

void screen_init(void);
void clear_screen(void);
void kprint(const char* str);
void kprint_at(const char* str, int col, int row);
void kprint_char(char c);
void kprint_colored(const char* str, uint8_t attr);
void set_cursor(int col, int row);
void get_cursor(int* col, int* row);
void set_text_attr(uint8_t attr);

#endif
