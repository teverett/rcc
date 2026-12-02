#include "msdos.h"

int main() {
    if (dos_cmdline_len() != 3) return 1;
    return dos_cmdline_char(1) + dos_cmdline_char(2) - 'A';
}
