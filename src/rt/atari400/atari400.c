#include "atari400.h"

unsigned char rt_a;
unsigned char *atari_mem;

unsigned char atari_peek(unsigned int addr) {
    atari_mem = (unsigned char *)addr;
    return atari_mem[0];
}

void atari_poke(unsigned int addr, unsigned char v) {
    atari_mem = (unsigned char *)addr;
    atari_mem[0] = v;
}

int atari_addr(unsigned char *p) {
    unsigned int u;
    u = (unsigned int)p;
    return u;
}

// PUT CHARACTERS (11) on IOCB 0 with ICBLL/ICBLH = 0, so CIO takes the byte
// from A instead of a buffer.
void atari_putch(unsigned char c) {
    rt_a = c;
    asm {
        ldai 11
        sta 834    ; ICCOM, $0342
        ldai 0
        sta 840    ; ICBLL, $0348
        sta 841    ; ICBLH
        ldxi 0     ; IOCB 0
        lda g_rt_a
        jsr 58454  ; CIOV, $E456
    }
}

void atari_puts(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        atari_putch(s[i]);
        i = i + 1;
    }
}

void atari_crout() {
    atari_putch(ATARI_EOL);
}

void atari_clrscr() {
    atari_putch(125);
}

void atari_bell() {
    atari_putch(253);
}

// GET CHARACTERS (7) on IOCB 0 with a zero length: CIO returns the byte in A.
unsigned char atari_getch() {
    asm {
        ldai 7
        sta 834    ; ICCOM
        ldai 0
        sta 840    ; ICBLL
        sta 841    ; ICBLH
        ldxi 0
        jsr 58454  ; CIOV
        sta g_rt_a
    }
    return rt_a;
}

unsigned char atari_keypressed() {
    asm {
        lda 764    ; CH, $02FC: $FF when no key is waiting
        sta g_rt_a
    }
    return rt_a != 255;
}

void atari_clearkey() {
    asm {
        ldai 255
        sta 764    ; CH
    }
}

void atari_position(int col, unsigned char row) {
    rt_a = row;
    asm {
        lda g_rt_a
        sta 84     ; ROWCRS, $54
    }
    rt_a = col;
    asm {
        lda g_rt_a
        sta 85     ; COLCRS, $55
    }
    rt_a = col >> 8;
    asm {
        lda g_rt_a
        sta 86     ; COLCRS+1
    }
}

int atari_cursor_col() {
    return atari_peek(85) + atari_peek(86) * 256;
}

unsigned char atari_cursor_row() {
    asm {
        lda 84     ; ROWCRS
        sta g_rt_a
    }
    return rt_a;
}

void atari_cursor(unsigned char visible) {
    rt_a = visible == 0;
    asm {
        lda g_rt_a
        sta 752    ; CRSINH, $02F0
    }
}

void atari_margins(unsigned char left, unsigned char right) {
    rt_a = left;
    asm {
        lda g_rt_a
        sta 82     ; LMARGN, $52
    }
    rt_a = right;
    asm {
        lda g_rt_a
        sta 83     ; RMARGN, $53
    }
}
