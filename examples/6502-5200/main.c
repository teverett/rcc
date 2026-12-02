#include "../../src/rt/atari5200/atari5200.h"

int main() {
    atari5200_init();
    atari5200_text();
    atari5200_setcolor(8, 0x3A);
    atari5200_puts("HELLO, WORLD!");
    atari5200_sound(0, 60, 0xAF);
    return 0;
}
