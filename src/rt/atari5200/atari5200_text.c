#include "atari5200.h"

// BIOS zero-page cells (see atari5200.h). CRITIC nonzero makes the VBLANK handler skip its
// shadow copies, so SDLSTL/SDLSTH can't be copied to ANTIC half-written.
#define CRITIC *(unsigned char *)0x0003u
#define SDLSTL *(unsigned char *)0x0005u
#define SDLSTH *(unsigned char *)0x0006u
#define SDMCTL *(unsigned char *)0x0007u

// Top 1K of the 5200's 16K RAM: screen memory (40x24, within one 4K block as ANTIC requires),
// then the display list (within one 1K block), then the cursor.
#define SCREEN 0x3C00u
#define DLIST 0x3FC0u
#define CURSOR_X *(unsigned char *)0x3FE0u
#define CURSOR_Y *(unsigned char *)0x3FE1u

#define COLS 40
#define ROWS 24
#define SCREEN_SIZE 960u

#define NEWLINE 10

#define DL_BLANK8 0x70
#define DL_MODE2 0x02
#define DL_LMS 0x40
#define DL_JVB 0x41
#define DMACTL_NORMAL_DL 0x22

void atari5200_cls() {
    unsigned char *p;
    unsigned int i;
    p = (unsigned char *)SCREEN;
    i = 0;
    while (i < SCREEN_SIZE) {
        p[i] = 0;
        i = i + 1;
    }
    CURSOR_X = 0;
    CURSOR_Y = 0;
}

void atari5200_text() {
    unsigned char *dl;
    unsigned char i;
    dl = (unsigned char *)DLIST;
    dl[0] = DL_BLANK8;
    dl[1] = DL_BLANK8;
    dl[2] = DL_BLANK8;
    dl[3] = DL_LMS | DL_MODE2;
    dl[4] = SCREEN & 0xFF;
    dl[5] = SCREEN >> 8;
    i = 1;
    while (i < ROWS) {
        dl[5 + i] = DL_MODE2;
        i = i + 1;
    }
    dl[29] = DL_JVB;
    dl[30] = DLIST & 0xFF;
    dl[31] = DLIST >> 8;
    atari5200_cls();
    CRITIC = 1;
    SDLSTL = DLIST & 0xFF;
    SDLSTH = DLIST >> 8;
    SDMCTL = DMACTL_NORMAL_DL;
    CRITIC = 0;
}

void atari5200_gotoxy(unsigned char x, unsigned char y) {
    if (x < COLS && y < ROWS) {
        CURSOR_X = x;
        CURSOR_Y = y;
    }
}

static void newline() {
    unsigned char *p;
    unsigned int i;
    CURSOR_X = 0;
    if (CURSOR_Y < ROWS - 1) {
        CURSOR_Y = CURSOR_Y + 1;
        return;
    }
    p = (unsigned char *)SCREEN;
    i = 0;
    while (i < SCREEN_SIZE - COLS) {
        p[i] = p[i + COLS];
        i = i + 1;
    }
    while (i < SCREEN_SIZE) {
        p[i] = 0;
        i = i + 1;
    }
}

void atari5200_putc(char c) {
    unsigned char code;
    unsigned char *p;
    if (c == NEWLINE) {
        newline();
        return;
    }
    if (c >= 'a' && c <= 'z') {
        c = c - 32;
    }
    if (c >= ' ' && c <= '_') {
        code = c - 32;
    } else {
        code = 0;
    }
    p = (unsigned char *)SCREEN;
    p[CURSOR_Y * COLS + CURSOR_X] = code;
    CURSOR_X = CURSOR_X + 1;
    if (CURSOR_X == COLS) {
        newline();
    }
}

void atari5200_puts(char *s) {
    while (*s) {
        atari5200_putc(*s);
        s = s + 1;
    }
}
