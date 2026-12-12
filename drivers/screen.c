#include "screen.h"
#include "ports.h"
#include "../lib/string.h"

#define VIDEO_ADDRESS 0xb8000
#define REG_SCREEN_CTRL 0x3d4
#define REG_SCREEN_DATA 0x3d5

static int cursor_offset = 0;
static uint8_t text_attr = WHITE_ON_BLACK;

static int get_offset(int col, int row) {
    return 2 * (row * VGA_WIDTH + col);
}

static int get_offset_row(int offset) {
    return offset / (2 * VGA_WIDTH);
}

static int get_offset_col(int offset) {
    return (offset - get_offset_row(offset) * 2 * VGA_WIDTH) / 2;
}

static void set_cursor_offset(int offset) {
    cursor_offset = offset;
    offset /= 2;
    port_byte_out(REG_SCREEN_CTRL, 14);
    port_byte_out(REG_SCREEN_DATA, (uint8_t)((offset >> 8) & 0xff));
    port_byte_out(REG_SCREEN_CTRL, 15);
    port_byte_out(REG_SCREEN_DATA, (uint8_t)(offset & 0xff));
}

static void scroll_if_needed(void) {
    if (cursor_offset < 2 * VGA_WIDTH * VGA_HEIGHT)
        return;

    uint8_t* vid = (uint8_t*)VIDEO_ADDRESS;
    int i;
    for (i = 1; i < VGA_HEIGHT; i++) {
        memcpy(
            vid + get_offset(0, i - 1),
            vid + get_offset(0, i),
            VGA_WIDTH * 2
        );
    }

    uint8_t* last = vid + get_offset(0, VGA_HEIGHT - 1);
    for (i = 0; i < VGA_WIDTH * 2; i += 2) {
        last[i] = ' ';
        last[i + 1] = text_attr;
    }

    cursor_offset = get_offset(0, VGA_HEIGHT - 1);
}

void screen_init(void) {
    text_attr = WHITE_ON_BLACK;
    clear_screen();
}

void set_text_attr(uint8_t attr) {
    text_attr = attr;
}

void clear_screen(void) {
    uint8_t* vid = (uint8_t*)VIDEO_ADDRESS;
    int i;
    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vid[i * 2] = ' ';
        vid[i * 2 + 1] = text_attr;
    }
    set_cursor_offset(0);
}

void set_cursor(int col, int row) {
    if (col < 0) col = 0;
    if (row < 0) row = 0;
    if (col >= VGA_WIDTH) col = VGA_WIDTH - 1;
    if (row >= VGA_HEIGHT) row = VGA_HEIGHT - 1;
    set_cursor_offset(get_offset(col, row));
}

void get_cursor(int* col, int* row) {
    *row = get_offset_row(cursor_offset);
    *col = get_offset_col(cursor_offset);
}

void kprint_char(char c) {
    uint8_t* vid = (uint8_t*)VIDEO_ADDRESS;
    int row = get_offset_row(cursor_offset);
    int col = get_offset_col(cursor_offset);

    if (c == '\n') {
        cursor_offset = get_offset(0, row + 1);
    } else if (c == '\r') {
        cursor_offset = get_offset(0, row);
    } else if (c == '\b') {
        if (cursor_offset >= 2) {
            cursor_offset -= 2;
            vid[cursor_offset] = ' ';
            vid[cursor_offset + 1] = text_attr;
        }
    } else if (c == '\t') {
        int spaces = 4 - (col % 4);
        while (spaces--) {
            vid[cursor_offset] = ' ';
            vid[cursor_offset + 1] = text_attr;
            cursor_offset += 2;
            scroll_if_needed();
        }
    } else {
        vid[cursor_offset] = (uint8_t)c;
        vid[cursor_offset + 1] = text_attr;
        cursor_offset += 2;
    }

    scroll_if_needed();
    set_cursor_offset(cursor_offset);
}

void kprint(const char* str) {
    while (*str) {
        kprint_char(*str++);
    }
}

void kprint_at(const char* str, int col, int row) {
    set_cursor(col, row);
    kprint(str);
}

void kprint_colored(const char* str, uint8_t attr) {
    uint8_t old = text_attr;
    text_attr = attr;
    kprint(str);
    text_attr = old;
}
