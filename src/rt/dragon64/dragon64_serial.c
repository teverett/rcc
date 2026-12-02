#include "dragon64.h"

void dragon64_serial_init(int baud) {
    unsigned char *acia;
    acia = (unsigned char *)DRAGON64_ACIA_DATA;
    acia[1] = 0;
    acia[3] = 144 | (baud & 15);
    acia[2] = 11;
}

void dragon64_serial_set_baud(int baud) {
    unsigned char *control;
    control = (unsigned char *)DRAGON64_ACIA_CONTROL;
    *control = (*control & 240) | (baud & 15);
}

int dragon64_serial_status() {
    unsigned char *status;
    status = (unsigned char *)DRAGON64_ACIA_STATUS;
    return *status;
}

int dragon64_serial_rx_ready() {
    unsigned char *status;
    status = (unsigned char *)DRAGON64_ACIA_STATUS;
    if (*status & DRAGON64_SERIAL_RX_FULL) return 1;
    return 0;
}

int dragon64_serial_tx_ready() {
    unsigned char *status;
    status = (unsigned char *)DRAGON64_ACIA_STATUS;
    if (*status & DRAGON64_SERIAL_TX_EMPTY) return 1;
    return 0;
}

void dragon64_serial_putc(unsigned char c) {
    unsigned char *acia;
    acia = (unsigned char *)DRAGON64_ACIA_DATA;
    while ((acia[1] & DRAGON64_SERIAL_TX_EMPTY) == 0) {
    }
    acia[0] = c;
}

void dragon64_serial_print(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        dragon64_serial_putc(s[i]);
        i = i + 1;
    }
}

int dragon64_serial_getc() {
    unsigned char *acia;
    acia = (unsigned char *)DRAGON64_ACIA_DATA;
    while ((acia[1] & DRAGON64_SERIAL_RX_FULL) == 0) {
    }
    return acia[0];
}

int dragon64_serial_poll() {
    unsigned char *acia;
    acia = (unsigned char *)DRAGON64_ACIA_DATA;
    if ((acia[1] & DRAGON64_SERIAL_RX_FULL) == 0) return -1;
    return acia[0];
}
