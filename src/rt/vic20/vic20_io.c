#include "vic20.h"

// Joystick lines, all active low: VIA 1 port A ($911F, no handshake) bit 2 up, bit 3 down, bit 4
// left (paddle X fire), bit 5 fire; VIA 2 port B ($9120) bit 7 right (paddle Y fire). The
// keyboard scan drives VIA 2 port B as the column output (DDRB $9122 all ones), so bit 7 is made
// an input only with interrupts off.

unsigned char io_a;
unsigned char io_j;
unsigned char io_ddr;

// io_a = VIA 2 port B, read with bit 7 an input.
static void read_right() {
    asm {
        sei
        lda 0x9122
        sta g_io_ddr
        andi 0x7F
        sta 0x9122
        lda 0x9120
        sta g_io_a
        lda g_io_ddr
        sta 0x9122
        cli
    }
}

unsigned char v20_joystick() {
    read_right();
    asm {
        lda g_io_a
        sta g_io_ddr
        lda 0x911F
        eori 0xFF
        sta g_io_a
        lsr g_io_a
        lsr g_io_a
        lda g_io_a
        andi 0x07
        sta g_io_j
        lda g_io_a
        andi 0x08
        sta g_io_a
        asl g_io_a
        lda g_io_j
        ora g_io_a
        sta g_io_j
        lda g_io_ddr
        bmi v20_joy_done
        lda g_io_j
        eori 0x08
        sta g_io_j
v20_joy_done:
    }
    return io_j;
}

unsigned char v20_paddle(unsigned char paddle) {
    if (paddle == 0) return *(unsigned char *)0x9008u;
    return *(unsigned char *)0x9009u;
}

unsigned char v20_paddle_fire(unsigned char paddle) {
    if (paddle == 0) return (*(unsigned char *)0x911Fu & 0x10) == 0;
    read_right();
    return (io_a & 0x80) == 0;
}
