#include "gameboy.h"

#define GAMEBOY_DIV 0xFF04
#define GAMEBOY_TIMA 0xFF05
#define GAMEBOY_TMA 0xFF06
#define GAMEBOY_TAC 0xFF07

unsigned char gameboy_div() { return gameboy_peek(GAMEBOY_DIV); }
unsigned char gameboy_timer_value() { return gameboy_peek(GAMEBOY_TIMA); }

void gameboy_timer_start(unsigned char clockSelect, unsigned char reload) {
    gameboy_poke(GAMEBOY_TMA, reload);
    gameboy_poke(GAMEBOY_TIMA, reload);
    gameboy_poke(GAMEBOY_TAC, clockSelect | GAMEBOY_TAC_ENABLE);
}

void gameboy_timer_stop() { gameboy_poke(GAMEBOY_TAC, gameboy_peek(GAMEBOY_TAC) & ~GAMEBOY_TAC_ENABLE); }
