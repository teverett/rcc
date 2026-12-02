#include "ace.h"

// ace_cursor_row/ace_cursor_col: ace_putchar()/ace_print()'s own cursor - not touched by the
// lower-level ace_putc()/ace_puts() (same split as src/rt/sol20/sol20.c's own
// sol20_putchar()-vs-sol20_putc() layering).
int ace_cursor_row;
int ace_cursor_col;

// Staging cell for a port I/O instruction's own byte - every z80 runtime in this project stages
// through a global the same way (see src/rt/sol20/sol20.c's own header comment): a C expression
// can't name a Z80 port directly, so the value crosses from C into the `asm{}` block through a
// fixed memory cell instead of a register or a C parameter.
unsigned char rt_a;

void ace_cls() {
    unsigned char *d;
    int i;
    d = (unsigned char *)ACE_DISPLAY_BASE;
    i = 0;
    while (i < ACE_COLS * ACE_ROWS) {
        d[i] = 32;
        i = i + 1;
    }
    ace_cursor_row = 0;
    ace_cursor_col = 0;
}

void ace_putc(int row, int col, unsigned char c) {
    unsigned char *d;
    d = (unsigned char *)ACE_DISPLAY_BASE;
    d[row * ACE_COLS + col] = c;
}

void ace_puts(int row, int col, char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        ace_putc(row, col + i, s[i]);
        i = i + 1;
    }
}

void ace_gotoxy(int row, int col) {
    ace_cursor_row = row;
    ace_cursor_col = col;
}

void ace_scroll() {
    unsigned char *d;
    int i;
    d = (unsigned char *)ACE_DISPLAY_BASE;
    i = 0;
    while (i < ACE_COLS * (ACE_ROWS - 1)) {
        d[i] = d[i + ACE_COLS];
        i = i + 1;
    }
    while (i < ACE_COLS * ACE_ROWS) {
        d[i] = 32;
        i = i + 1;
    }
}

void ace_newline() {
    ace_cursor_col = 0;
    if (ace_cursor_row == ACE_ROWS - 1) {
        ace_scroll();
    } else {
        ace_cursor_row = ace_cursor_row + 1;
    }
}

void ace_putchar(unsigned char c) {
    if (c == 10) {
        ace_newline();
        return;
    }
    ace_putc(ace_cursor_row, ace_cursor_col, c);
    ace_cursor_col = ace_cursor_col + 1;
    if (ace_cursor_col >= ACE_COLS) {
        ace_newline();
    }
}

void ace_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        ace_putchar(s[i]);
        i = i + 1;
    }
}

void ace_define_char(unsigned char code, unsigned char *pattern) {
    unsigned char *f;
    int i;
    f = (unsigned char *)(ACE_CHARSET_BASE + (unsigned int)code * ACE_CHAR_BYTES);
    i = 0;
    while (i < ACE_CHAR_BYTES) {
        f[i] = pattern[i];
        i = i + 1;
    }
}

unsigned char ace_key_row(unsigned char row) {
    unsigned char rows[8];
    rows[0] = 254;
    rows[1] = 253;
    rows[2] = 251;
    rows[3] = 247;
    rows[4] = 239;
    rows[5] = 223;
    rows[6] = 191;
    rows[7] = 127;
    rt_a = rows[row];
    asm {
        ld a, [g_rt_a]
        in a, [254]  ; port is A:$FE - A already holds the half-row select byte
        ld [g_rt_a], a
    }
    return rt_a;
}

void ace_speaker_out(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [254], a  ; $FE - clicks the speaker out; bit 3 drives MIC-OUT
    }
}

void ace_click() {
    ace_speaker_out(0);
}

unsigned char ace_ear_in() {
    asm {
        in a, [254]  ; $FE - clicks the speaker in; bit 5 of the result is EAR-IN
        ld [g_rt_a], a
    }
    return rt_a;
}
