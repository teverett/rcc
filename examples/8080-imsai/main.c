#include "../../src/rt/imsai/imsai.h"

int main() {
    imsai_sio_init(IMSAI_SIO_X16 | IMSAI_SIO_BITS8 | IMSAI_SIO_STOP1, IMSAI_SIO_COMMAND_DEFAULT);
    imsai_puts("HELLO, WORLD!\r\n");
    return 0;
}
