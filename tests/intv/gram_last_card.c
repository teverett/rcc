// EXPECT: 0
// DUMP: 0x39F8:8 = 0001 0002 0004 0008 0010 0020 0040 0080
// DUMP: 0x0200:1 = 09FD
#include "../../src/rt/intv/intv.h"

static const unsigned char diagonal[8] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80};

int main() {
    intv_gram_define(63, &diagonal[0]);
    intv_backtab_poke(0, 0, intv_cs_gram_word(63, INTV_GREEN));
    return 0;
}
