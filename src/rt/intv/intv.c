#include "intv.h"

#define INTV_STIC_MOB_X 0x0000u
#define INTV_STIC_MOB_Y 0x0008u
#define INTV_STIC_MOB_A 0x0010u
#define INTV_STIC_MOB_COLL 0x0018u
#define INTV_DISPLAY_ENABLE 0x0020u
#define INTV_MODE_SELECT 0x0021u
#define INTV_COLOR_STACK0 0x0028u
#define INTV_BORDER_COLOR 0x002Cu
#define INTV_H_DELAY 0x0030u
#define INTV_V_DELAY 0x0031u
#define INTV_EDGE_MASK 0x0032u
#define INTV_PSG_BASE 0x01F0u
#define INTV_BACKTAB_BASE 0x0200u
#define INTV_GRAM_BASE 0x3800u

#define INTV_CARD_SHIFT_MUL 8u
#define INTV_SEL_GRAM 0x0800u
#define INTV_FG3 0x1000u

void intv_set_color_stack(unsigned int index, unsigned int color) {
    *(unsigned int *)(INTV_COLOR_STACK0 + index) = color;
}

void intv_set_border_color(unsigned int color) { *(unsigned int *)INTV_BORDER_COLOR = color; }

void intv_enable_display() { *(unsigned int *)INTV_DISPLAY_ENABLE = 1; }

void intv_set_color_stack_mode() {
    asm {
        mvii 33,r1
        mvi [r1],r0
    }
}

void intv_set_fgbg_mode() { *(unsigned int *)INTV_MODE_SELECT = 0; }

void intv_set_scroll(unsigned int dx, unsigned int dy) {
    *(unsigned int *)INTV_H_DELAY = dx & 7u;
    *(unsigned int *)INTV_V_DELAY = dy & 7u;
}

void intv_set_edge_mask(unsigned int left, unsigned int top) {
    unsigned int v;
    v = 0;
    if (left) v = 1;
    if (top) v = v + 2;
    *(unsigned int *)INTV_EDGE_MASK = v;
}

void intv_backtab_poke(unsigned int row, unsigned int col, unsigned int value) {
    *(unsigned int *)(INTV_BACKTAB_BASE + row * INTV_BACKTAB_COLS + col) = value;
}

void intv_backtab_fill(unsigned int value) {
    unsigned int i;
    for (i = 0; i < INTV_BACKTAB_ROWS * INTV_BACKTAB_COLS; i++) *(unsigned int *)(INTV_BACKTAB_BASE + i) = value;
}

unsigned int intv_cs_grom_word(unsigned int card, unsigned int fg) {
    return ((card & 0xFFu) * INTV_CARD_SHIFT_MUL) + (fg & 7u);
}

unsigned int intv_cs_gram_word(unsigned int card, unsigned int fg) {
    unsigned int w;
    w = ((card & 0x3Fu) * INTV_CARD_SHIFT_MUL) + INTV_SEL_GRAM + (fg & 7u);
    if (fg & 8u) w = w + INTV_FG3;
    return w;
}

unsigned int intv_colored_squares_word(unsigned int a, unsigned int b, unsigned int c, unsigned int d) {
    unsigned int w;
    w = INTV_FG3 + (a & 7u) + ((b & 7u) * 8u) + ((c & 7u) * 64u) + ((d & 3u) * 512u);
    if (d & 4u) w = w + 0x2000u;
    return w;
}

unsigned int intv_fgbg_word(unsigned int card, unsigned int gram, unsigned int fg, unsigned int bg) {
    unsigned int w;
    w = ((card & 0x3Fu) * INTV_CARD_SHIFT_MUL) + (fg & 7u) + ((bg & 3u) * 512u);
    if (gram) w = w + INTV_SEL_GRAM;
    if (bg & 4u) w = w + 0x2000u;
    if (bg & 8u) w = w + 0x1000u;
    return w;
}

unsigned int intv_print(unsigned int row, unsigned int col, const char *s, unsigned int fg) {
    unsigned int pos;
    unsigned int i;
    int c;
    pos = row * INTV_BACKTAB_COLS + col;
    for (i = 0; s[i]; i++) {
        c = s[i] - 32;
        *(unsigned int *)(INTV_BACKTAB_BASE + pos) = intv_cs_grom_word(c, fg);
        pos++;
    }
    return pos;
}

void intv_mob_set(unsigned int mob, unsigned int xreg, unsigned int yreg, unsigned int areg) {
    *(unsigned int *)(INTV_STIC_MOB_X + mob) = xreg;
    *(unsigned int *)(INTV_STIC_MOB_Y + mob) = yreg;
    *(unsigned int *)(INTV_STIC_MOB_A + mob) = areg;
}

unsigned int intv_mob_attr(unsigned int card, unsigned int gram, unsigned int color) {
    unsigned int w;
    if (gram) {
        w = ((card & 0x3Fu) * INTV_CARD_SHIFT_MUL) + INTV_SEL_GRAM;
    } else {
        w = (card & 0xFFu) * INTV_CARD_SHIFT_MUL;
    }
    w = w + (color & 7u);
    if (color & 8u) w = w + INTV_FG3;
    return w;
}

unsigned int intv_mob_collision(unsigned int mob) { return *(unsigned int *)(INTV_STIC_MOB_COLL + mob) & 0x03FFu; }

void intv_mob_clear_collision(unsigned int mob) { *(unsigned int *)(INTV_STIC_MOB_COLL + mob) = 0; }

void intv_gram_define(unsigned int card, const unsigned char *rows) {
    unsigned int i;
    unsigned int base;
    base = INTV_GRAM_BASE + (card & 0x3Fu) * 8u;
    for (i = 0; i < 8; i++) *(unsigned int *)(base + i) = rows[i] & 0xFFu;
}

void intv_psg_write(unsigned int reg, unsigned int value) {
    *(unsigned int *)(INTV_PSG_BASE + (reg & 15u)) = value & 0xFFu;
}

unsigned int intv_psg_read(unsigned int reg) { return *(unsigned int *)(INTV_PSG_BASE + (reg & 15u)) & 0xFFu; }

void intv_psg_tone(unsigned int channel, unsigned int period) {
    intv_psg_write(INTV_PSG_TONE_A_LO + channel, period & 0xFFu);
    intv_psg_write(INTV_PSG_TONE_A_HI + channel, (period >> 8) & 0x0Fu);
}

void intv_psg_volume(unsigned int channel, unsigned int volume) { intv_psg_write(INTV_PSG_VOLUME_A + channel, volume & 0x3Fu); }

void intv_psg_mixer(unsigned int flags) { intv_psg_write(INTV_PSG_MIXER, flags & 0x3Fu); }

void intv_psg_noise(unsigned int period) { intv_psg_write(INTV_PSG_NOISE, period & 0x1Fu); }

void intv_psg_envelope(unsigned int period, unsigned int shape) {
    intv_psg_write(INTV_PSG_ENVELOPE_LO, period & 0xFFu);
    intv_psg_write(INTV_PSG_ENVELOPE_HI, (period >> 8) & 0xFFu);
    intv_psg_write(INTV_PSG_ENVELOPE_SHAPE, shape & 0x0Fu);
}

void intv_psg_silence() {
    unsigned int ch;
    for (ch = 0; ch < 3; ch++) intv_psg_volume(ch, 0);
    intv_psg_mixer(0x3Fu);
}

unsigned int intv_read_controller(unsigned int which) {
    unsigned int v;
    v = intv_psg_read(which ? INTV_PSG_PORT_LEFT : INTV_PSG_PORT_RIGHT);
    return (~v) & 0xFFu;
}
