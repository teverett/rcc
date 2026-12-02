#include "../../src/rt/coleco/coleco.h"

int main() {
    coleco_vdp_init_text_mode();
    coleco_cls();
    coleco_puts(10, 9, "HELLO, WORLD!");
    return 0;
}
