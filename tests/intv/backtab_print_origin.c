// EXPECT: 5
// DUMP: 0x0200:5 = 01A2 012A 0162 0162 017A
#include "../../src/rt/intv/intv.h"

int main() {
    intv_backtab_fill(0x0FFF);
    return intv_print(0, 0, "TELLO", INTV_RED);
}
