// EXPECT: 0
// DUMP: 0x0214:2 = 36D1 3A53
// DUMP: 0x02EE:2 = 3A53 3A53
#include "../../src/rt/intv/intv.h"

int main() {
    if (intv_colored_squares_word(1, 2, 3, 7) != 0x36D1u) return 1;
    if (intv_colored_squares_word(0, 0, 0, 4) != 0x3000u) return 2;
    if (intv_colored_squares_word(7, 0, 0, 3) != 0x1607u) return 3;
    if (intv_fgbg_word(10, 1, 3, 13) != 0x3A53u) return 4;
    if (intv_fgbg_word(63, 0, 7, 6) != 0x25FFu) return 5;
    if (intv_fgbg_word(0, 0, 0, 8) != 0x1000u) return 6;
    intv_backtab_fill(intv_fgbg_word(10, 1, 3, 13));
    intv_backtab_poke(1, 0, intv_colored_squares_word(1, 2, 3, 7));
    return 0;
}
