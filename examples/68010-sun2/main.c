#include "../../src/rt/sun2/sun2.h"

int main() {
    const char *msg = "Hello from a Sun-2!\r\n";
    while (*msg) sun2_putc(*msg++);

    if (sun2_fb_present()) {
        int i;
        sun2_fb_clear();
        for (i = 0; i < 100; i++) sun2_set_pixel(i, i);
        sun2_fwritestr("Drew a diagonal line.\r\n");
    }

    sun2_initkey();
    sun2_putc('0' + (sun2_getkey() & 1));
    sun2_putc('\r');
    sun2_putc('\n');
    return 0;
}
