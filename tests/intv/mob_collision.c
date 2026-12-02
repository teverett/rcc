// EXPECT: 0
// DUMP: 0x0018:8 = 0000 0000 0000 0000 0000 0000 0000 0000
#include "../../src/rt/intv/intv.h"

int main() {
    *(unsigned int *)0x001A = 0x03FF;
    if (intv_mob_collision(2) != 0x03FBu) return 1;
    if (!(intv_mob_collision(2) & INTV_MOB_COLL_BORDER)) return 2;
    intv_mob_clear_collision(2);
    if (intv_mob_collision(2) != 0) return 3;
    intv_mob_set(7, 0, 0, 0);
    return 0;
}
