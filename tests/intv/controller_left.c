// EXPECT: 165
// CONTROLLER: 0xFF,0x5A
#include "../../src/rt/intv/intv.h"

int main() {
    if (intv_read_controller(INTV_CONTROLLER_RIGHT) != 0) return 1000;
    return intv_read_controller(INTV_CONTROLLER_LEFT);
}
