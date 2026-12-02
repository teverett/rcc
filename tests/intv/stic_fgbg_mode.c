// EXPECT: 0
// DUMP: 0x0032:1 = 0002
// MODE: fgbg display: off
#include "../../src/rt/intv/intv.h"

int main() {
    intv_set_color_stack_mode();
    intv_set_fgbg_mode();
    intv_set_edge_mask(0, 1);
    return 0;
}
