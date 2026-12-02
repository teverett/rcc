#include "../../src/rt/pcboot/pcboot.h"

int main() {
    pcboot_clear_screen();
    pcboot_puts("hello");
    return 0;
}
