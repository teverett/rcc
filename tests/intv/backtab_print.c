// EXPECT: 41
// DUMP: 0x0226:3 = 0146 014E 000E
// DUMP: 0x0229:1 = 0000
#include "../../src/rt/intv/intv.h"

int main() {
    return intv_print(1, 18, "HI!", INTV_YELLOW);
}
