// EXPECT: 0
// DUMP: 0x0004:1 = 0350
// DUMP: 0x000C:1 = 0CA0
// DUMP: 0x0014:1 = 381C
#include "../../src/rt/intv/intv.h"

int main() {
    if (intv_mob_attr(3, 1, INTV_PINK) != 0x181Cu) return 1;
    if (intv_mob_attr(200, 0, INTV_RED) != 0x0642u) return 2;
    if (intv_mob_attr(255, 0, 15) != 0x17FFu) return 3;
    intv_mob_set(4, 0x50 | INTV_MOBX_VISB | INTV_MOBX_INTR, 0x20 | INTV_MOBY_YRES | INTV_MOBY_YFLIP | INTV_MOBY_XFLIP,
                 intv_mob_attr(3, 1, INTV_PINK) | INTV_MOBA_PRIO);
    return 0;
}
