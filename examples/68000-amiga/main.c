#include "amiga.h"

int main(void) {
    amiga_open_dos();
    amiga_puts("Hello, Amiga!\n");
    amiga_close_dos();
    return 0;
}
