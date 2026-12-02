#include "atari400.h"

unsigned char atari_gcolor;

unsigned char atari_graphics(unsigned char mode) {
    atari_close(6);
    return atari_open(6, "S:", ((mode & 48) ^ 16) | 12, mode & 15);
}

void atari_color(unsigned char c) {
    atari_gcolor = c;
}

unsigned char atari_plot(int x, unsigned char y) {
    atari_position(x, y);
    return atari_put_byte(6, atari_gcolor);
}

unsigned char atari_drawto(int x, unsigned char y) {
    atari_position(x, y);
    atari_poke(763, atari_gcolor);  // ATACHR, $02FB
    return atari_xio(17, 6, 12, 0, "S:");
}

unsigned char atari_fill(int x, unsigned char y, unsigned char fill) {
    atari_position(x, y);
    atari_poke(763, atari_gcolor);
    atari_poke(765, fill);  // FILDAT, $02FD
    return atari_xio(18, 6, 12, 0, "S:");
}

int atari_locate(int x, unsigned char y) {
    atari_position(x, y);
    return atari_get_byte(6);
}

void atari_setcolor(unsigned char reg, unsigned char hue, unsigned char lum) {
    if (reg > 4) return;
    atari_poke(708 + reg, (hue & 15) * 16 + (lum & 14));  // COLOR0, $02C4
}

void atari_setpcolor(unsigned char n, unsigned char hue, unsigned char lum) {
    atari_poke(704 + (n & 3), (hue & 15) * 16 + (lum & 14));  // PCOLR0, $02C0
}

int atari_screen_addr() {
    return atari_peek(88) + atari_peek(89) * 256;  // SAVMSC, $58
}

int atari_dlist_addr() {
    return atari_peek(560) + atari_peek(561) * 256;  // SDLSTL, $0230
}
