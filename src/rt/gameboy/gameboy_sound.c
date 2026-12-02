#include "gameboy.h"

unsigned char gameboy_sound_peek(unsigned int reg) { return gameboy_peek(reg); }
void gameboy_sound_poke(unsigned int reg, unsigned char value) { gameboy_poke(reg, value); }
