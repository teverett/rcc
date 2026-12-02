#include "bbc.h"

unsigned char bbc_word_a;
unsigned char bbc_word_carry;
// The first eight bytes of a parameter block, as four 16-bit words, and a 32-bit value; copied
// into and out of the block by asm, which keeps this object small.
int bbc_word_w0;
int bbc_word_w1;
int bbc_word_w2;
int bbc_word_w3;
long bbc_word_long;

// Parameter block shared by every OSWORD call; 14 bytes covers ENVELOPE, the largest.
unsigned char bbc_word_block[16];
// OSWORD 13's result, kept apart from the shared block for the graphics cursor accessors.
unsigned char bbc_gcursor[8];

void bbc_osword(unsigned char a) {
    bbc_word_a = a;
    asm {
        ldxi g_bbc_word_block
        ldyi_hi g_bbc_word_block
        lda g_bbc_word_a
        jsr 65521  ; OSWORD, $FFF1
        ldai 0
        bcc bbc_osword_cc
        ldai 1
bbc_osword_cc:
        sta g_bbc_word_carry
    }
}

// Issues OSWORD `a` with block bytes 0-7 set from w0..w3, each low byte first.
void bbc_osword_words(unsigned char a, int w0, int w1, int w2, int w3) {
    bbc_word_w0 = w0;
    bbc_word_w1 = w1;
    bbc_word_w2 = w2;
    bbc_word_w3 = w3;
    asm {
        lda g_bbc_word_w0
        sta g_bbc_word_block
        lda g_bbc_word_w0+1
        sta g_bbc_word_block+1
        lda g_bbc_word_w1
        sta g_bbc_word_block+2
        lda g_bbc_word_w1+1
        sta g_bbc_word_block+3
        lda g_bbc_word_w2
        sta g_bbc_word_block+4
        lda g_bbc_word_w2+1
        sta g_bbc_word_block+5
        lda g_bbc_word_w3
        sta g_bbc_word_block+6
        lda g_bbc_word_w3+1
        sta g_bbc_word_block+7
    }
    bbc_osword(a);
}

int bbc_readline(char *buf, unsigned char max) {
    int i;
    bbc_osword_words(0, (int)buf, max | (32 << 8), 255, 0);
    if (bbc_word_carry) {
        buf[0] = 0;
        return -1;
    }
    i = 0;
    while (i < max && buf[i] != 13) i = i + 1;
    buf[i] = 0;
    return i;
}

long bbc_read_clock(unsigned char a) {
    bbc_osword(a);
    asm {
        lda g_bbc_word_block
        sta g_bbc_word_long
        lda g_bbc_word_block+1
        sta g_bbc_word_long+1
        lda g_bbc_word_block+2
        sta g_bbc_word_long+2
        lda g_bbc_word_block+3
        sta g_bbc_word_long+3
    }
    return bbc_word_long;
}

void bbc_write_clock(unsigned char a, long t) {
    bbc_word_long = t;
    asm {
        lda g_bbc_word_long
        sta g_bbc_word_block
        lda g_bbc_word_long+1
        sta g_bbc_word_block+1
        lda g_bbc_word_long+2
        sta g_bbc_word_block+2
        lda g_bbc_word_long+3
        sta g_bbc_word_block+3
        ldai 0
        sta g_bbc_word_block+4
    }
    bbc_osword(a);
}

long bbc_time() {
    return bbc_read_clock(1);
}

void bbc_set_time(long t) {
    bbc_write_clock(2, t);
}

long bbc_interval_timer() {
    return bbc_read_clock(3);
}

void bbc_set_interval_timer(long t) {
    bbc_write_clock(4, t);
}

// OSWORD 5/6 take a 32-bit address; the top half $FFFF names the I/O processor (OSBYTE &82).
unsigned char bbc_io_read(int addr) {
    bbc_osword_words(5, addr, -1, 0, 0);
    return bbc_word_block[4];
}

void bbc_io_write(int addr, unsigned char value) {
    bbc_osword_words(6, addr, -1, value, 0);
}

void bbc_sound(int channel, int amplitude, int pitch, int duration) {
    bbc_osword_words(7, channel, amplitude, pitch, duration);
}

void bbc_envelope(unsigned char n, unsigned char t, unsigned char ps1, unsigned char ps2, unsigned char ps3,
                  unsigned char ns1, unsigned char ns2, unsigned char ns3, unsigned char ar, unsigned char dr,
                  unsigned char sr, unsigned char rr, unsigned char targetAmp, unsigned char repeats) {
    bbc_word_block[8] = ar;
    bbc_word_block[9] = dr;
    bbc_word_block[10] = sr;
    bbc_word_block[11] = rr;
    bbc_word_block[12] = targetAmp;
    bbc_word_block[13] = repeats;
    bbc_osword_words(8, n | (t << 8), ps1 | (ps2 << 8), ps3 | (ns1 << 8), ns2 | (ns3 << 8));
}

unsigned char bbc_point(int x, int y) {
    bbc_osword_words(9, x, y, 0, 0);
    return bbc_word_block[4];
}

void bbc_read_char_def(unsigned char c, unsigned char *def) {
    int i;
    bbc_osword_words(10, c, 0, 0, 0);
    i = 0;
    while (i < 8) {
        def[i] = bbc_word_block[i + 1];
        i = i + 1;
    }
}

unsigned char bbc_read_palette(unsigned char logical) {
    bbc_osword_words(11, logical, 0, 0, 0);
    return bbc_word_block[1];
}

void bbc_write_palette(unsigned char logical, unsigned char physical) {
    bbc_osword_words(12, logical | (physical << 8), 0, 0, 0);
}

void bbc_read_graphics_cursor() {
    bbc_osword(13);
    asm {
        lda g_bbc_word_block
        sta g_bbc_gcursor
        lda g_bbc_word_block+1
        sta g_bbc_gcursor+1
        lda g_bbc_word_block+2
        sta g_bbc_gcursor+2
        lda g_bbc_word_block+3
        sta g_bbc_gcursor+3
        lda g_bbc_word_block+4
        sta g_bbc_gcursor+4
        lda g_bbc_word_block+5
        sta g_bbc_gcursor+5
        lda g_bbc_word_block+6
        sta g_bbc_gcursor+6
        lda g_bbc_word_block+7
        sta g_bbc_gcursor+7
    }
}

int bbc_graphics_previous_x() {
    return bbc_gcursor[0] | (bbc_gcursor[1] << 8);
}

int bbc_graphics_previous_y() {
    return bbc_gcursor[2] | (bbc_gcursor[3] << 8);
}

int bbc_graphics_cursor_x() {
    return bbc_gcursor[4] | (bbc_gcursor[5] << 8);
}

int bbc_graphics_cursor_y() {
    return bbc_gcursor[6] | (bbc_gcursor[7] << 8);
}
