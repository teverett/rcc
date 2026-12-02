// EXPECT: 0
// DUMP: 0x3810:8 = 00FC 0066 0066 007C 0066 0066 0066 00E7
#include "../../src/rt/intv/intv.h"

static const unsigned char letter_r[8] = {0xFC, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x66, 0xE7};

int main() {
    intv_gram_define(2, &letter_r[0]);
    if (*(unsigned int *)0x3817 != 0xE7u) return 1;
    return 0;
}
