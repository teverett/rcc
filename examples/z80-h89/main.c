#include "../../src/rt/h89/h89.h"

int main() {
    unsigned char c;
    h89_puts("HELLO, WORLD!\r\n");
    c = h89_getc();
    h89_putc(c);
    return 0;
}
