// EXPECT: 129
// CONTROLLER: 0x7E,0xFF
#include "../../src/rt/intv/intv.h"

int main() {
    if (intv_read_controller(INTV_CONTROLLER_LEFT) != 0) return 1000;
    return intv_read_controller(INTV_CONTROLLER_RIGHT);
}
