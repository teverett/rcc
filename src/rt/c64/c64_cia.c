#include "c64.h"

#define CIA1 0xDC00u
#define CIA2 0xDD00u
#define CIA1_PRA *(unsigned char *)0xDC00u
#define CIA1_PRB *(unsigned char *)0xDC01u
#define CIA1_DDRA *(unsigned char *)0xDC02u
#define CIA1_TOD_10THS *(unsigned char *)0xDC08u
#define CIA1_TOD_SEC *(unsigned char *)0xDC09u
#define CIA1_TOD_MIN *(unsigned char *)0xDC0Au
#define CIA1_TOD_HR *(unsigned char *)0xDC0Bu
#define CIA1_CRB *(unsigned char *)0xDC0Fu
#define CRB_ALARM 0x80
#define POTX *(unsigned char *)0xD419u
#define POTY *(unsigned char *)0xD41Au

// The joystick lines are active low, on bits 0-4 of the port's CIA 1 register.
static unsigned char port_lines(unsigned char port) {
    if (port == 1) return CIA1_PRB;
    return CIA1_PRA;
}

unsigned char c64_joystick(unsigned char port) {
    return (port_lines(port) ^ 0x1F) & 0x1F;
}

// CIA 1 port A bits 6-7 select which control port's paddles the SID samples (%01 port 1, %10
// port 2). The KERNAL's keyboard scan writes port A from the IRQ, so interrupts stay off while
// the selection is in place, and port A is left at $7F, as the scan leaves it. The SID updates
// POTX/POTY every 512 cycles; the wait loop lasts longer than that.
unsigned char c64_paddle(unsigned char port, unsigned char paddle) {
    unsigned char ddr;
    unsigned char v;
    unsigned char i;
    asm {
        sei
    }
    ddr = CIA1_DDRA;
    CIA1_DDRA = 0xC0;
    if (port == 1) {
        CIA1_PRA = 0x40;
    } else {
        CIA1_PRA = 0x80;
    }
    i = 0;
    while (i < 64) {
        i = i + 1;
    }
    if (paddle == 0) {
        v = POTX;
    } else {
        v = POTY;
    }
    CIA1_PRA = 0x7F;
    CIA1_DDRA = ddr;
    asm {
        cli
    }
    return v;
}

unsigned char c64_paddle_fire(unsigned char port, unsigned char paddle) {
    unsigned char bit;
    bit = 4;
    if (paddle != 0) bit = 8;
    return (port_lines(port) & bit) == 0;
}

void c64_tod_read(unsigned char *t) {
    t[0] = CIA1_TOD_HR;
    t[1] = CIA1_TOD_MIN;
    t[2] = CIA1_TOD_SEC;
    t[3] = CIA1_TOD_10THS;
}

// CRB bit 7 clear makes the TOD registers set the clock rather than the alarm.
void c64_tod_write(unsigned char *t) {
    CIA1_CRB = CIA1_CRB & (255 - CRB_ALARM);
    CIA1_TOD_HR = t[0];
    CIA1_TOD_MIN = t[1];
    CIA1_TOD_SEC = t[2];
    CIA1_TOD_10THS = t[3];
}

unsigned char c64_cia_read(unsigned char cia, unsigned char reg) {
    if (cia == 2) return *(unsigned char *)(CIA2 + (reg & 15));
    return *(unsigned char *)(CIA1 + (reg & 15));
}

void c64_cia_write(unsigned char cia, unsigned char reg, unsigned char value) {
    if (cia == 2) {
        *(unsigned char *)(CIA2 + (reg & 15)) = value;
    } else {
        *(unsigned char *)(CIA1 + (reg & 15)) = value;
    }
}
