#include "../../src/rt/gameboy/gameboy.h"

// A solid 8x8 tile (every pixel at color index 3, the darkest shade under the default BGP
// below): both bitplanes of every row set.
unsigned char solidTile[16] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

int main() {
    unsigned char x;
    unsigned char frame;

    gameboy_lcd_off();
    gameboy_load_tile_pattern(1, &solidTile);
    for (x = 0; x < 5; x++) gameboy_set_tile(x, 0, 1);
    gameboy_set_bg_palette(0xE4);
    gameboy_set_scroll(0, 0);
    gameboy_lcd_on(GAMEBOY_LCDC_BG_ENABLE);

    gameboy_timer_start(GAMEBOY_TAC_CLOCK_256, 0);

    gameboy_puts("HELLO GAMEBOY");

    for (frame = 0; frame < 4; frame++) gameboy_wait_vblank();

    return 1;
}
