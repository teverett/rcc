#include "zx81.h"

#define ZX81_NEWLINE 118
#define ZX81_SV_RAMTOP 16388u
#define ZX81_SV_D_FILE 16396u

// Staging cells for values an `asm` block reads or writes: locals and parameters live in the IX
// frame, which the blocks below either replace or can't name.
unsigned char rt_a;
unsigned int rt_frames;

void zx81_show(unsigned int frames) {
    rt_frames = frames;
    asm {
        push ix
        call 3883  ; ROM SLOW ($0F2B) - the ROM's display routine takes over IX
        ld de, [g_rt_frames]
    zx81_show_next:
        ld a, d
        or e
        jp z, zx81_show_done
        ld a, [16436]  ; FRAMES low byte, decremented once per frame
        ld b, a
    zx81_show_wait:
        ld a, [16436]
        cp b
        jp z, zx81_show_wait
        dec de
        jp zx81_show_next
    zx81_show_done:
        call 3875  ; ROM FAST ($0F23)
        pop ix
    }
}

unsigned char zx81_key_row(unsigned char row) {
    unsigned char rows[8];
    rows[0] = 254;
    rows[1] = 253;
    rows[2] = 251;
    rows[3] = 247;
    rows[4] = 239;
    rows[5] = 223;
    rows[6] = 191;
    rows[7] = 127;
    rt_a = rows[row & 7];
    asm {
        ld a, [g_rt_a]
        in a, [254]  ; port is A:$FE - A already holds the half-row select byte
        ld [g_rt_a], a
    }
    return rt_a;
}

unsigned char zx81_char_code(unsigned char c) {
    if (c >= 'a' && c <= 'z') return c - 'a' + 38;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 38;
    if (c >= '0' && c <= '9') return c - '0' + 28;
    if (c == ' ') return 0;
    if (c == '"') return 11;
    if (c == '$') return 13;
    if (c == ':') return 14;
    if (c == '?') return 15;
    if (c == '(') return 16;
    if (c == ')') return 17;
    if (c == '>') return 18;
    if (c == '<') return 19;
    if (c == '=') return 20;
    if (c == '+') return 21;
    if (c == '-') return 22;
    if (c == '*') return 23;
    if (c == '/') return 24;
    if (c == ';') return 25;
    if (c == ',') return 26;
    if (c == '.') return 27;
    return 15;
}

unsigned int zx81_cell(unsigned char row, unsigned char col) {
    unsigned char *sv;
    unsigned char *p;
    unsigned char r;
    unsigned char c;
    if (row >= ZX81_ROWS) return 0;
    sv = (unsigned char *)ZX81_SV_D_FILE;
    p = (unsigned char *)(sv[0] + (sv[1] << 8));
    p = p + 1;
    r = 0;
    while (r < row) {
        while (*p != ZX81_NEWLINE) p = p + 1;
        p = p + 1;
        r = r + 1;
    }
    c = 0;
    while (c < col) {
        if (*p == ZX81_NEWLINE) return 0;
        p = p + 1;
        c = c + 1;
    }
    if (*p == ZX81_NEWLINE) return 0;
    return (unsigned int)p;
}

unsigned char zx81_put_code(unsigned char row, unsigned char col, unsigned char code) {
    unsigned int addr;
    unsigned char *p;
    addr = zx81_cell(row, col);
    if (addr == 0) return 0;
    p = (unsigned char *)addr;
    *p = code;
    return 1;
}

unsigned char zx81_print_at(unsigned char row, unsigned char col, const char *s) {
    unsigned int addr;
    unsigned char *p;
    unsigned char n;
    n = 0;
    addr = zx81_cell(row, col);
    if (addr == 0) return 0;
    p = (unsigned char *)addr;
    while (s[n] != 0 && *p != ZX81_NEWLINE) {
        *p = zx81_char_code(s[n]);
        p = p + 1;
        n = n + 1;
    }
    return n;
}

void zx81_cls() {
    unsigned char *sv;
    unsigned char *p;
    unsigned char r;
    sv = (unsigned char *)ZX81_SV_D_FILE;
    p = (unsigned char *)(sv[0] + (sv[1] << 8));
    p = p + 1;
    r = 0;
    while (r < ZX81_ROWS) {
        while (*p != ZX81_NEWLINE) {
            *p = 0;
            p = p + 1;
        }
        p = p + 1;
        r = r + 1;
    }
}

void zx81_copy() {
    asm {
        call 2153  ; ROM COPY ($0869)
    }
}

unsigned int zx81_ramtop() {
    unsigned char *sv;
    sv = (unsigned char *)ZX81_SV_RAMTOP;
    return sv[0] + (sv[1] << 8);
}
