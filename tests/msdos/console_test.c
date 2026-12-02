#include "msdos.h"
#include "results.h"

char line[32];

int main() {
    dos_putchar('[');
    dos_putchar('p');
    dos_putchar('c');
    dos_putchar(']');
    dos_puts("[puts]");
    dos_print("[print]$tail");
    dos_direct_output('[');
    dos_direct_output('d');
    dos_direct_output('o');
    dos_direct_output(']');
    check(dos_kbhit() != 0);
    check(dos_getchar() == 'A');
    check(dos_getch() == 'B');
    check(dos_getch_raw() == 'C');
    check(dos_gets(&line[0], 20) == 5);
    check(streq(&line[0], "hello"));
    check(dos_direct_input() == 'X');
    check(dos_getch() == 'Y');
    check(dos_getch_raw() == 'Z');
    finish();
    return 0;
}
