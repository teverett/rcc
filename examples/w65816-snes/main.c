#include "../../src/rt/snes/snes.h"

// A minimal SNES demo: fills the whole 32x32 BG1 tilemap with one solid-color tile, then uses
// the joypad to let the viewer cycle through eight background colors - visible proof that
// display setup (snes_init()/snes_set_bg_mode()/snes_set_main_screen()), VRAM/CGRAM access
// (snes_vram_write_block()/snes_set_palette_color()), vblank timing (snes_wait_vblank()) and
// joypad input (snes_joypad_read()) all work together. There is no text here (the SNES has no
// built-in font - a program supplies its own tile graphics; drawing one is out of scope for this
// minimal example).

// An array bound must be a plain literal number in this C subset, not a parenthesized constant
// expression - even one that folds to a literal at preprocessing time (see docs/language.md).
#define TILEMAP_ENTRIES 1024

static unsigned int tile_pattern[16];   // one 8x8 2bpp tile, 16 words (bitplane-interleaved rows)
static unsigned int tilemap[TILEMAP_ENTRIES];

static void build_solid_tile(void) {
    unsigned char row;
    // 2bpp format: each row is two bytes (bitplane 0, bitplane 1), packed MSB-first per pixel.
    // All pixels set to color index 1 means bitplane 0 all 1s, bitplane 1 all 0s.
    for (row = 0; row < 8; row++) {
        tile_pattern[row] = 0x00FF;
    }
    for (row = 8; row < 16; row++) {
        tile_pattern[row] = 0x0000;
    }
}

static void build_tilemap(void) {
    unsigned int i;
    for (i = 0; i < TILEMAP_ENTRIES; i++) tilemap[i] = 0;  // tile 0, palette 0, no flip
}

int main(void) {
    unsigned char color_index;
    unsigned int joy;

    snes_init();
    build_solid_tile();
    build_tilemap();

    snes_set_bg_mode(0, 0);
    snes_set_bg_tilemap(0, 0, 0);  // BG1 tilemap at VRAM word 0, 32x32
    snes_set_bg_chr_base(1, 0, 0, 0);  // BG1 tile data at VRAM word 0x1000 (4KB unit 1)
    snes_vram_write_block(0, &tilemap[0], TILEMAP_ENTRIES);
    snes_vram_write_block(0x1000, &tile_pattern[0], 16);
    snes_set_main_screen(SNES_SCREEN_BG1);

    color_index = 0;
    snes_set_palette_color(1, 31, 0, 0);
    snes_display_on();

    for (;;) {
        snes_wait_vblank();
        joy = snes_joypad_read(0);
        if (joy & SNES_BTN_A) {
            color_index = (unsigned char)((color_index + 1) & 7);
            switch (color_index) {
                case 0: snes_set_palette_color(1, 31, 0, 0); break;
                case 1: snes_set_palette_color(1, 0, 31, 0); break;
                case 2: snes_set_palette_color(1, 0, 0, 31); break;
                case 3: snes_set_palette_color(1, 31, 31, 0); break;
                case 4: snes_set_palette_color(1, 0, 31, 31); break;
                case 5: snes_set_palette_color(1, 31, 0, 31); break;
                case 6: snes_set_palette_color(1, 31, 31, 31); break;
                default: snes_set_palette_color(1, 10, 10, 10); break;
            }
        }
    }
}
