#include "vic20.h"

// $900E: auxiliary color in bits 4-7, volume in bits 0-3. $900F: background color in bits 4-7,
// normal (1) or inverse (0) mode in bit 3, border color in bits 0-2. $9003 bit 7 and $9004 hold
// the raster line's bit 0 and bits 8-1. The register updates are asm: the VIC-20 has little RAM,
// and each is a few instructions.
#define VIC 0x9000u
#define VIC_COLUMNS 2
#define VIC_VOICE 10
#define COLUMNS_VA9 0x80
#define HIBASE *(unsigned char *)0x0288u
#define COLOR_RAM 0x9400u

unsigned char vic_a;
unsigned int vic_w;

unsigned char v20_vic_read(unsigned char reg) {
    return *(unsigned char *)(VIC + reg);
}

void v20_vic_write(unsigned char reg, unsigned char value) {
    *(unsigned char *)(VIC + reg) = value;
}

void v20_border(unsigned char color) {
    vic_a = color;
    asm {
        lda g_vic_a
        andi 7
        sta g_vic_a
        lda 0x900F
        andi 0xF8
        ora g_vic_a
        sta 0x900F
    }
}

void v20_background(unsigned char color) {
    vic_a = color;
    asm {
        asl g_vic_a
        asl g_vic_a
        asl g_vic_a
        asl g_vic_a
        lda 0x900F
        andi 0x0F
        ora g_vic_a
        sta 0x900F
    }
}

unsigned char v20_border_color() {
    asm {
        lda 0x900F
        andi 7
        sta g_vic_a
    }
    return vic_a;
}

unsigned char v20_background_color() {
    asm {
        lda 0x900F
        sta g_vic_a
        lsr g_vic_a
        lsr g_vic_a
        lsr g_vic_a
        lsr g_vic_a
    }
    return vic_a;
}

void v20_inverse_mode(unsigned char on) {
    vic_a = on;
    asm {
        lda g_vic_a
        beq v20_inverse_off
        lda 0x900F
        andi 0xF7
        jmp v20_inverse_store
v20_inverse_off:
        lda 0x900F
        andi 0xF7
        eori 0x08
v20_inverse_store:
        sta 0x900F
    }
}

void v20_aux_color(unsigned char color) {
    vic_a = color;
    asm {
        asl g_vic_a
        asl g_vic_a
        asl g_vic_a
        asl g_vic_a
        lda 0x900E
        andi 0x0F
        ora g_vic_a
        sta 0x900E
    }
}

void v20_volume(unsigned char volume) {
    vic_a = volume;
    asm {
        lda g_vic_a
        andi 0x0F
        sta g_vic_a
        lda 0x900E
        andi 0xF0
        ora g_vic_a
        sta 0x900E
    }
}

void v20_sound(unsigned char voice, unsigned char freq) {
    *(unsigned char *)(VIC + VIC_VOICE + (voice & 3)) = 0x80 | freq;
}

void v20_sound_stop(unsigned char voice) {
    *(unsigned char *)(VIC + VIC_VOICE + (voice & 3)) = 0;
}

void v20_sound_off() {
    asm {
        ldai 0
        sta 0x900A
        sta 0x900B
        sta 0x900C
        sta 0x900D
        lda 0x900E
        andi 0xF0
        sta 0x900E
    }
}

static unsigned int cell(unsigned char col, unsigned char row) {
    return row * 22 + col;
}

// Color RAM follows the screen's address bit 9 ($9002 bit 7): $9600 for a screen at $1E00,
// $9400 for one at $1000.
static unsigned char *color_cell(unsigned char col, unsigned char row) {
    unsigned int base;
    base = COLOR_RAM;
    if (v20_vic_read(VIC_COLUMNS) & COLUMNS_VA9) base = base + 0x200;
    return (unsigned char *)(base + cell(col, row));
}

void v20_poke_char(unsigned char col, unsigned char row, unsigned char code, unsigned char color) {
    *(unsigned char *)((HIBASE << 8) + cell(col, row)) = code;
    *color_cell(col, row) = color;
}

unsigned char v20_peek_char(unsigned char col, unsigned char row) {
    return *(unsigned char *)((HIBASE << 8) + cell(col, row));
}

// Color RAM is four bits wide.
unsigned char v20_peek_color(unsigned char col, unsigned char row) {
    return *color_cell(col, row) & 15;
}

unsigned int v20_raster() {
    asm {
        lda 0x9004
        sta g_vic_w
        ldai 0
        sta g_vic_w+1
        asl g_vic_w
        rol g_vic_w+1
        lda 0x9003
        bpl v20_raster_even
        lda g_vic_w
        eori 1
        sta g_vic_w
v20_raster_even:
    }
    return vic_w;
}

void v20_wait_raster(unsigned int line) {
    while (v20_raster() != line) {
    }
}

unsigned char v20_lightpen_x() {
    asm {
        lda 0x9006
        sta g_vic_a
    }
    return vic_a;
}

unsigned char v20_lightpen_y() {
    asm {
        lda 0x9007
        sta g_vic_a
    }
    return vic_a;
}
