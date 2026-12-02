// EXPECT: 0
// DUMP: 0x0030:3 = 0003 0001 0003
// MODE: color-stack display: on
#include "../../src/rt/intv/intv.h"

int main() {
    intv_set_fgbg_mode();
    intv_set_color_stack_mode();
    intv_set_scroll(3, 9);
    intv_set_edge_mask(1, 1);
    intv_enable_display();
    return 0;
}
