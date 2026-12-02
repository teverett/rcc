// Prints a greeting in Graphics Mode I. ti_vdp_init_text_mode() comes first: the program starts at
// rcc's own _start, not through the console's cartridge boot, so the VDP may be in any mode.
#include "../../src/rt/ti994a/ti994a.h"

int main() {
    ti_vdp_init_text_mode();
    ti_cls();
    ti_puts(10, 9, "HELLO, WORLD!");
    return 0;
}
