#include "../../src/rt/ipx/ipx.h"

int main() {
    char buf[12];
    int len;
    int sum;

    len = ipx_itoa(-1234, &buf[0]);
    if (len != 5 || ipx_strlen(&buf[0]) != 5) {
        ipx_halt();
    }

    sum = ipx_abs(buf[0]) + ipx_abs(buf[1]);  // '-' (45) + '1' (49)

    ipx_memset(&buf[0], 0, 12);
    ipx_strcpy(&buf[0], "ipx");
    if (ipx_strcmp(&buf[0], "ipx") != 0) {
        ipx_halt();
    }

    return sum;
}
