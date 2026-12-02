#include "../../src/rt/msx/msx.h"

int printed;

int main() {
    msx_init_text_mode();
    msx_set_colors(15, 1, 1);
    msx_locate(1, 1);
    msx_puts("HELLO, WORLD!");
    printed = printed + 13;
    return printed;
}
