#include "gameboy.h"

#define GAMEBOY_LCDC 0xFF40
#define GAMEBOY_STAT 0xFF41
#define GAMEBOY_SCY 0xFF42
#define GAMEBOY_SCX 0xFF43
#define GAMEBOY_LY 0xFF44
#define GAMEBOY_LYC 0xFF45
#define GAMEBOY_BGP 0xFF47
#define GAMEBOY_OBP0 0xFF48
#define GAMEBOY_OBP1 0xFF49
#define GAMEBOY_WY 0xFF4A
#define GAMEBOY_WX 0xFF4B

#define GAMEBOY_VRAM_TILE_DATA 0x8000
#define GAMEBOY_VRAM_BG_MAP_9800 0x9800
#define GAMEBOY_VRAM_BG_MAP_9C00 0x9C00

void gameboy_lcd_on(unsigned char flags) { gameboy_poke(GAMEBOY_LCDC, flags | GAMEBOY_LCDC_ON); }
void gameboy_lcd_off() { gameboy_poke(GAMEBOY_LCDC, gameboy_peek(GAMEBOY_LCDC) & ~GAMEBOY_LCDC_ON); }
unsigned char gameboy_lcdc() { return gameboy_peek(GAMEBOY_LCDC); }

unsigned char gameboy_stat() { return gameboy_peek(GAMEBOY_STAT); }
unsigned char gameboy_ly() { return gameboy_peek(GAMEBOY_LY); }
void gameboy_set_lyc(unsigned char line) { gameboy_poke(GAMEBOY_LYC, line); }

void gameboy_set_scroll(unsigned char scx, unsigned char scy) {
    gameboy_poke(GAMEBOY_SCX, scx);
    gameboy_poke(GAMEBOY_SCY, scy);
}

void gameboy_set_window_pos(unsigned char wx, unsigned char wy) {
    gameboy_poke(GAMEBOY_WX, wx);
    gameboy_poke(GAMEBOY_WY, wy);
}

void gameboy_set_bg_palette(unsigned char palette) { gameboy_poke(GAMEBOY_BGP, palette); }

void gameboy_set_obj_palette(unsigned char which, unsigned char palette) {
    if (which == 0) {
        gameboy_poke(GAMEBOY_OBP0, palette);
    } else {
        gameboy_poke(GAMEBOY_OBP1, palette);
    }
}

void gameboy_wait_vblank() {
    while (gameboy_ly() >= 144) {
    }
    while (gameboy_ly() < 144) {
    }
}

static unsigned int bgMapBase() {
    if (gameboy_lcdc() & GAMEBOY_LCDC_BG_MAP_9C00) return GAMEBOY_VRAM_BG_MAP_9C00;
    return GAMEBOY_VRAM_BG_MAP_9800;
}

void gameboy_set_tile(unsigned char x, unsigned char y, unsigned char tile) {
    gameboy_poke(bgMapBase() + (unsigned int)y * 32 + x, tile);
}

unsigned char gameboy_get_tile(unsigned char x, unsigned char y) {
    return gameboy_peek(bgMapBase() + (unsigned int)y * 32 + x);
}

void gameboy_load_tile_pattern(unsigned char index, const unsigned char *data) {
    unsigned int addr;
    int i;
    addr = GAMEBOY_VRAM_TILE_DATA + (unsigned int)index * 16;
    for (i = 0; i < 16; i++) gameboy_poke(addr + i, data[i]);
}
