#include "sol20.h"

// sol20_putchar()/sol20_print()'s own cursor - not touched by the lower-level sol20_putc()/
// sol20_puts() (same split as trs80.c's own trs80_putc()-vs-trs80_putchar() layering).
int sol20_cursor_row;
int sol20_cursor_col;

// Staging cell for a port I/O instruction's own byte - see sol20.h's own header comment for why
// this can't just be a local/parameter.
unsigned char rt_a;

void sol20_cls() {
    unsigned char *v;
    int i;
    v = (unsigned char *)SOL20_VIDEO_BASE;
    i = 0;
    while (i < SOL20_COLS * SOL20_ROWS) {
        v[i] = 32;
        i = i + 1;
    }
    sol20_cursor_row = 0;
    sol20_cursor_col = 0;
}

void sol20_putc(int row, int col, unsigned char c) {
    unsigned char *v;
    v = (unsigned char *)SOL20_VIDEO_BASE;
    v[row * SOL20_COLS + col] = c;
}

void sol20_puts(int row, int col, char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        sol20_putc(row, col + i, s[i]);
        i = i + 1;
    }
}

void sol20_gotoxy(int row, int col) {
    sol20_cursor_row = row;
    sol20_cursor_col = col;
}

void sol20_scroll() {
    unsigned char *v;
    int i;
    v = (unsigned char *)SOL20_VIDEO_BASE;
    i = 0;
    while (i < SOL20_COLS * (SOL20_ROWS - 1)) {
        v[i] = v[i + SOL20_COLS];
        i = i + 1;
    }
    while (i < SOL20_COLS * SOL20_ROWS) {
        v[i] = 32;
        i = i + 1;
    }
}

void sol20_newline() {
    sol20_cursor_col = 0;
    if (sol20_cursor_row == SOL20_ROWS - 1) {
        sol20_scroll();
    } else {
        sol20_cursor_row = sol20_cursor_row + 1;
    }
}

void sol20_putchar(unsigned char c) {
    if (c == 10) {
        sol20_newline();
        return;
    }
    sol20_putc(sol20_cursor_row, sol20_cursor_col, c);
    sol20_cursor_col = sol20_cursor_col + 1;
    if (sol20_cursor_col >= SOL20_COLS) {
        sol20_newline();
    }
}

void sol20_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        sol20_putchar(s[i]);
        i = i + 1;
    }
}

unsigned char sol20_sdi_status() {
    asm {
        in a, [248]  ; SOL20_SDI_STATUS ($F8)
        ld [g_rt_a], a
    }
    return rt_a;
}

void sol20_sdi_write_data(unsigned char value) {
    rt_a = value;
    asm {
        ld a, [g_rt_a]
        out [249], a  ; SOL20_SDI_DATA ($F9)
    }
}

unsigned char sol20_sdi_read_data() {
    asm {
        in a, [249]  ; SOL20_SDI_DATA ($F9)
        ld [g_rt_a], a
    }
    return rt_a;
}

void sol20_sdi_putc(unsigned char c) {
    while (!(sol20_sdi_status() & SOL20_SDI_TBRE)) {
    }
    sol20_sdi_write_data(c);
}

void sol20_sdi_puts(char *s) {
    while (*s) {
        sol20_sdi_putc(*s);
        s = s + 1;
    }
}

unsigned char sol20_sdi_getc() {
    while (!(sol20_sdi_status() & SOL20_SDI_DR)) {
    }
    return sol20_sdi_read_data();
}

unsigned char sol20_aux_status() {
    asm {
        in a, [250]  ; SOL20_AUX_STATUS ($FA)
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char sol20_kbd_read() {
    asm {
        in a, [252]  ; SOL20_KBD_DATA ($FC)
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char sol20_kbd_ready() {
    return !(sol20_aux_status() & SOL20_AUX_KBD_READY);
}

unsigned char sol20_kbd_getc() {
    while (!sol20_kbd_ready()) {
    }
    return sol20_kbd_read() & 0x7Fu;
}

unsigned char sol20_sense_switches() {
    asm {
        in a, [255]  ; SOL20_SENSE_SWITCHES ($FF)
        ld [g_rt_a], a
    }
    return rt_a;
}
