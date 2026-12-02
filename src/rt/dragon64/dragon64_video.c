#include "dragon64.h"

// Per mode (DRAGON64_MODE_*): $FF22 bits 7-4 (A/G, GM2-GM0), SAM V2-V0, width, height, and bits
// per pixel (0 for text).
unsigned char dragon64_mode_vdg[9] = {0, 128, 144, 160, 176, 192, 208, 224, 240};
unsigned char dragon64_mode_sam[9] = {0, 1, 1, 2, 3, 4, 5, 6, 6};
int dragon64_mode_width[9] = {32, 64, 128, 128, 128, 128, 128, 128, 256};
int dragon64_mode_height[9] = {16, 64, 64, 64, 96, 96, 192, 192, 192};
unsigned char dragon64_mode_bpp[9] = {0, 2, 1, 2, 1, 2, 1, 2, 1};

int dragon64_cur_mode;
unsigned dragon64_cur_base = 1024;

// Writes a SAM register bit: register pair `bit` (0-2 V0-V2, 3-9 F0-F6) is cleared by a write
// to its even address and set by a write to its odd address; the data written is ignored.
void dragon64_sam_bit(int bit, int on) {
    unsigned char *sam;
    sam = (unsigned char *)DRAGON64_SAM_BASE;
    if (on) {
        sam[bit * 2 + 1] = 0;
    } else {
        sam[bit * 2] = 0;
    }
}

void dragon64_video_mode(int mode, int css) {
    unsigned char *pb;
    unsigned char v;
    if (mode < 0 || mode > DRAGON64_MODE_RG6) return;
    pb = (unsigned char *)DRAGON64_PIA1_DB;
    v = dragon64_mode_vdg[mode];
    if (css) v = v | 8;
    *pb = v | (*pb & 7);
    v = dragon64_mode_sam[mode];
    dragon64_sam_bit(0, v & 1);
    dragon64_sam_bit(1, v & 2);
    dragon64_sam_bit(2, v & 4);
    dragon64_cur_mode = mode;
}

void dragon64_video_base(unsigned addr) {
    int i;
    unsigned f;
    f = addr >> 9;
    i = 0;
    while (i < 7) {
        dragon64_sam_bit(3 + i, (f >> i) & 1);
        i = i + 1;
    }
    dragon64_cur_base = f << 9;
}

int dragon64_get_mode() {
    return dragon64_cur_mode;
}

int dragon64_gfx_width() {
    return dragon64_mode_width[dragon64_cur_mode];
}

int dragon64_gfx_height() {
    return dragon64_mode_height[dragon64_cur_mode];
}

void dragon64_gfx_cls(int color) {
    unsigned char *p;
    unsigned char fill;
    unsigned count;
    unsigned i;
    int bpp;
    bpp = dragon64_mode_bpp[dragon64_cur_mode];
    if (bpp == 0) return;
    if (bpp == 1) {
        fill = 0;
        if (color & 1) fill = 255;
    } else {
        fill = (color & 3) * 85;
    }
    count = dragon64_mode_width[dragon64_cur_mode] / (8 / bpp) * dragon64_mode_height[dragon64_cur_mode];
    p = (unsigned char *)dragon64_cur_base;
    i = 0;
    while (i < count) {
        p[i] = fill;
        i = i + 1;
    }
}

// Byte offset of pixel (x, y) in the current page, or -1 if it is off-screen or in text mode;
// sets *shift to the pixel's bit position within that byte.
int dragon64_gfx_locate(int x, int y, int *shift) {
    int bpp;
    int per_byte;
    int w;
    bpp = dragon64_mode_bpp[dragon64_cur_mode];
    if (bpp == 0) return -1;
    w = dragon64_mode_width[dragon64_cur_mode];
    if (x < 0 || y < 0 || x >= w || y >= dragon64_mode_height[dragon64_cur_mode]) return -1;
    per_byte = 8 / bpp;
    *shift = (per_byte - 1 - x % per_byte) * bpp;
    return y * (w / per_byte) + x / per_byte;
}

void dragon64_gfx_pset(int x, int y, int color) {
    unsigned char *p;
    int off;
    int shift;
    unsigned char mask;
    off = dragon64_gfx_locate(x, y, &shift);
    if (off < 0) return;
    mask = 1;
    if (dragon64_mode_bpp[dragon64_cur_mode] == 2) mask = 3;
    p = (unsigned char *)dragon64_cur_base;
    p[off] = (p[off] & (255 - (mask << shift))) | ((color & mask) << shift);
}

int dragon64_gfx_point(int x, int y) {
    unsigned char *p;
    int off;
    int shift;
    unsigned char mask;
    off = dragon64_gfx_locate(x, y, &shift);
    if (off < 0) return -1;
    mask = 1;
    if (dragon64_mode_bpp[dragon64_cur_mode] == 2) mask = 3;
    p = (unsigned char *)dragon64_cur_base;
    return (p[off] >> shift) & mask;
}
