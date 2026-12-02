// EXPECT: 0
// DUMP: 0x0028:5 = 0001 0002 000F 000A 0003
#include "../../src/rt/intv/intv.h"

int main() {
    intv_set_color_stack(0, INTV_BLUE);
    intv_set_color_stack(1, INTV_RED);
    intv_set_color_stack(2, INTV_PURPLE);
    intv_set_color_stack(3, INTV_ORANGE);
    intv_set_border_color(INTV_TAN);
    if ((*(unsigned int *)0x002A & 0xFu) != 15u) return 1;
    if ((*(unsigned int *)0x002C & 0xFu) != 3u) return 2;
    return 0;
}
