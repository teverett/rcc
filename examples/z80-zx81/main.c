#include "../../src/rt/zx81/zx81.h"

int main() {
    zx81_cls();
    zx81_print_at(10, 8, "HELLO FROM RCC");
    zx81_put_code(12, 8, zx81_char_code('Z') + ZX81_INVERSE);
    zx81_show(50);
    return zx81_key_row(5);
}
