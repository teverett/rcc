// EXPECT: 0
// DUMP: 0x0200:3 = 0147 1829 2829
// DUMP: 0x02EF:1 = 0000
#include "../../src/rt/intv/intv.h"

int main() {
    if (intv_cs_grom_word(INTV_GROM_CARD('H'), INTV_WHITE) != 0x0147u) return 1;
    if (intv_cs_grom_word(255, 15) != 0x07FFu) return 2;
    if (intv_cs_gram_word(5, INTV_CYAN) != 0x1829u) return 3;
    if (intv_cs_gram_word(63, 7) != 0x09FFu) return 4;
    intv_backtab_poke(0, 0, intv_cs_grom_word(INTV_GROM_CARD('H'), INTV_WHITE));
    intv_backtab_poke(0, 1, intv_cs_gram_word(5, INTV_CYAN));
    intv_backtab_poke(0, 2, intv_cs_gram_word(5, INTV_BLUE) | INTV_CS_ADVANCE);
    return 0;
}
