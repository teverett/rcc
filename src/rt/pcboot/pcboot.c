#include "pcboot.h"

#define PCBOOT_VGA_BASE 0xB8000
#define PCBOOT_COLUMNS 80
#define PCBOOT_ROWS 25

unsigned char pcboot_row;
unsigned char pcboot_col;
unsigned char pcboot_attr = 0x07;

void pcboot_set_attr(unsigned char attr) {
    pcboot_attr = attr;
}

void pcboot_set_cursor(unsigned char row, unsigned char col) {
    pcboot_row = row;
    pcboot_col = col;
}

void pcboot_putchar(unsigned char c) {
    int offset;
    offset = (pcboot_row * PCBOOT_COLUMNS + pcboot_col) * 2;
    *(unsigned char *)(PCBOOT_VGA_BASE + offset) = c;
    *(unsigned char *)(PCBOOT_VGA_BASE + offset + 1) = pcboot_attr;
    pcboot_col = pcboot_col + 1;
    if (pcboot_col >= PCBOOT_COLUMNS) {
        pcboot_col = 0;
        pcboot_row = pcboot_row + 1;
        if (pcboot_row >= PCBOOT_ROWS) {
            pcboot_row = 0;
        }
    }
}

void pcboot_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        pcboot_putchar(s[i]);
        i = i + 1;
    }
}

void pcboot_clear_screen() {
    int i;
    i = 0;
    while (i < PCBOOT_COLUMNS * PCBOOT_ROWS) {
        *(unsigned char *)(PCBOOT_VGA_BASE + i * 2) = ' ';
        *(unsigned char *)(PCBOOT_VGA_BASE + i * 2 + 1) = pcboot_attr;
        i = i + 1;
    }
    pcboot_row = 0;
    pcboot_col = 0;
}
