#include "gameboy.h"

#define GAMEBOY_P1 0xFF00
#define GAMEBOY_SB 0xFF01
#define GAMEBOY_SC 0xFF02
#define GAMEBOY_IF 0xFF0F
#define GAMEBOY_IE 0xFFFF

unsigned char gameboy_peek(unsigned int addr) { return *(unsigned char *)addr; }
void gameboy_poke(unsigned int addr, unsigned char value) { *(unsigned char *)addr = value; }

void gameboy_set_interrupts_enabled(unsigned char mask) { gameboy_poke(GAMEBOY_IE, mask); }
unsigned char gameboy_interrupt_flags() { return gameboy_peek(GAMEBOY_IF); }
void gameboy_clear_interrupt_flags(unsigned char mask) {
    gameboy_poke(GAMEBOY_IF, gameboy_peek(GAMEBOY_IF) & ~mask);
}

// P1's button/direction select bits are active low (0 selects that group); both set (0x30)
// deselects both, the neutral idle state this leaves the register in afterward.
unsigned char gameboy_joypad() {
    unsigned char dirs;
    unsigned char buttons;
    unsigned char result;
    gameboy_poke(GAMEBOY_P1, 0x20);
    dirs = ~gameboy_peek(GAMEBOY_P1) & 0x0F;
    gameboy_poke(GAMEBOY_P1, 0x10);
    buttons = ~gameboy_peek(GAMEBOY_P1) & 0x0F;
    gameboy_poke(GAMEBOY_P1, 0x30);
    result = buttons << 4;
    result = result | dirs;
    return result;
}

// SC bit 0 selects the internal clock (so this runs stand-alone, with nothing attached to the
// link port) and bit 7 starts the transfer; the hardware clears bit 7 on its own once all 8 bits
// have shifted out.
void gameboy_putc(char c) {
    unsigned char b;
    b = c;
    gameboy_poke(GAMEBOY_SB, b);
    gameboy_poke(GAMEBOY_SC, 0x81);
    while (gameboy_peek(GAMEBOY_SC) & 0x80) {
    }
}

void gameboy_puts(char *s) {
    while (*s) {
        gameboy_putc(*s);
        s++;
    }
}
