// Mode 2 "X" demo for the Amstrad CPC - see ../../src/rt/cpc/cpc.h for what the runtime covers.
#include "../../src/rt/cpc/cpc.h"

int main() {
    unsigned char x;
    cpc_set_mode(2);
    cpc_set_pen(0, 0);   // paper: black
    cpc_set_pen(1, 26);  // ink: bright white
    cpc_set_pen(16, 1);  // border: blue
    cpc_cls();
    x = 0;
    while (x < 32) {
        cpc_set_pixel(100 + x, 76 - x, 1);
        cpc_set_pixel(100 + x, 76 + x, 1);
        x = x + 1;
    }
    return 0;
}
