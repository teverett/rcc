#include "oric.h"

#define VIA_ORB *(unsigned char *)0x0300u
#define VIA_DDRB *(unsigned char *)0x0302u
#define VIA_DDRA *(unsigned char *)0x0303u
#define VIA_PCR *(unsigned char *)0x030Cu
#define VIA_IFR *(unsigned char *)0x030Du
#define VIA_ORA_NH *(unsigned char *)0x030Fu

// PCR values for the AY bus, with CA2 = BC1 and CB2 = BDIR as manual outputs (CA2 control in
// bits 3-1, CB2 in bits 7-5: 110 drives the line low, 111 high). Bits 0 and 4 pick the CA1/CB1
// edges and are kept as they are.
#define PCR_EDGE_BITS 0x11
#define PCR_AY_INACTIVE 0xCC
#define PCR_AY_READ 0xCE
#define PCR_AY_WRITE 0xEC
#define PCR_AY_LATCH 0xEE

#define IFR_CA1 0x02
#define IFR_CB1 0x10

#define PB_ROW 0x07
#define PB_SENSE 0x08
#define PB_STROBE 0x10
#define PB_RELAY 0x40
#define PB_TAPE_OUT 0x80

// ay_write()/ay_read() run with interrupts already disabled by their caller.
static unsigned char ay_latch(unsigned char reg) {
    unsigned char edges;
    edges = VIA_PCR & PCR_EDGE_BITS;
    VIA_DDRA = 0xFF;
    VIA_PCR = edges | PCR_AY_INACTIVE;
    VIA_ORA_NH = reg;
    VIA_PCR = edges | PCR_AY_LATCH;
    VIA_PCR = edges | PCR_AY_INACTIVE;
    return edges;
}

static void ay_write(unsigned char reg, unsigned char value) {
    unsigned char edges;
    edges = ay_latch(reg);
    VIA_ORA_NH = value;
    VIA_PCR = edges | PCR_AY_WRITE;
    VIA_PCR = edges | PCR_AY_INACTIVE;
}

static unsigned char ay_read(unsigned char reg) {
    unsigned char edges;
    unsigned char v;
    edges = ay_latch(reg);
    VIA_DDRA = 0x00;
    VIA_PCR = edges | PCR_AY_READ;
    v = VIA_ORA_NH;
    VIA_PCR = edges | PCR_AY_INACTIVE;
    VIA_DDRA = 0xFF;
    return v;
}

void oric_ay_write(unsigned char reg, unsigned char value) {
    asm {
        sei
    }
    ay_write(reg, value);
    asm {
        cli
    }
}

unsigned char oric_ay_read(unsigned char reg) {
    unsigned char v;
    asm {
        sei
    }
    v = ay_read(reg);
    asm {
        cli
    }
    return v;
}

void oric_sound_tone(int channel, unsigned int period) {
    oric_ay_write(channel * 2, period & 255);
    oric_ay_write(channel * 2 + 1, (period >> 8) & 15);
}

void oric_sound_noise(unsigned char period) {
    oric_ay_write(ORIC_AY_NOISE, period & 31);
}

// R7 bits 0-2 disable tone and bits 3-5 disable noise on channels A-C; bit 6 set makes I/O
// port A an output.
void oric_sound_mixer(unsigned char tone_mask, unsigned char noise_mask) {
    oric_ay_write(ORIC_AY_MIXER, 64 | ((tone_mask & 7) ^ 7) | (((noise_mask & 7) ^ 7) << 3));
}

void oric_sound_volume(int channel, unsigned char level) {
    oric_ay_write(ORIC_AY_VOLUME_A + channel, level & 31);
}

void oric_sound_envelope(unsigned int period, unsigned char shape) {
    oric_ay_write(ORIC_AY_ENV_LO, period & 255);
    oric_ay_write(ORIC_AY_ENV_HI, (period >> 8) & 255);
    oric_ay_write(ORIC_AY_ENV_SHAPE, shape & 15);
}

void oric_sound_off() {
    oric_ay_write(ORIC_AY_VOLUME_A, 0);
    oric_ay_write(ORIC_AY_VOLUME_B, 0);
    oric_ay_write(ORIC_AY_VOLUME_C, 0);
    oric_ay_write(ORIC_AY_MIXER, 127);
}

// Selects the row, makes the AY's I/O port A an output, drives the given column pattern (0 bits
// low) and reads the sense line, all with interrupts disabled.
static int key_sense(int row, unsigned char columns) {
    unsigned char r7;
    int down;
    asm {
        sei
    }
    r7 = ay_read(ORIC_AY_MIXER);
    if ((r7 & 64) == 0) ay_write(ORIC_AY_MIXER, r7 | 64);
    VIA_DDRB = (VIA_DDRB | PB_ROW) & (255 - PB_SENSE);
    VIA_ORB = (VIA_ORB & (255 - PB_ROW)) | (row & PB_ROW);
    ay_write(ORIC_AY_PORT_A, columns);
    down = 0;
    if (VIA_ORB & PB_SENSE) down = 1;
    asm {
        cli
    }
    return down;
}

int oric_key_down(int row, int col) {
    return key_sense(row, 255 - (1 << col));
}

unsigned char oric_key_row(int row) {
    unsigned char mask;
    int col;
    mask = 0;
    col = 0;
    while (col < 8) {
        if (key_sense(row, 255 - (1 << col))) mask = mask | (1 << col);
        col = col + 1;
    }
    return mask;
}

int oric_key_any() {
    int row;
    int found;
    found = 0;
    row = 0;
    while (row < 8) {
        if (key_sense(row, 0)) found = 1;
        row = row + 1;
    }
    return found;
}

int oric_lprint(unsigned char c) {
    unsigned char edges;
    int i;
    int acked;
    asm {
        sei
    }
    edges = VIA_PCR & PCR_EDGE_BITS;
    VIA_PCR = edges | PCR_AY_INACTIVE;
    VIA_DDRA = 0xFF;
    VIA_ORB = VIA_ORB | PB_STROBE;
    VIA_DDRB = VIA_DDRB | PB_STROBE;
    VIA_ORA_NH = c;
    VIA_IFR = IFR_CA1;
    VIA_ORB = VIA_ORB & (255 - PB_STROBE);
    VIA_ORB = VIA_ORB | PB_STROBE;
    acked = 0;
    i = 0;
    while (i < 2000 && acked == 0) {
        if (VIA_IFR & IFR_CA1) acked = 1;
        i = i + 1;
    }
    VIA_IFR = IFR_CA1;
    asm {
        cli
    }
    return acked;
}

void oric_tape_motor(int on) {
    asm {
        sei
    }
    VIA_DDRB = VIA_DDRB | PB_RELAY;
    if (on) {
        VIA_ORB = VIA_ORB | PB_RELAY;
    } else {
        VIA_ORB = VIA_ORB & (255 - PB_RELAY);
    }
    asm {
        cli
    }
}

void oric_tape_out(int level) {
    asm {
        sei
    }
    VIA_DDRB = VIA_DDRB | PB_TAPE_OUT;
    if (level) {
        VIA_ORB = VIA_ORB | PB_TAPE_OUT;
    } else {
        VIA_ORB = VIA_ORB & (255 - PB_TAPE_OUT);
    }
    asm {
        cli
    }
}

int oric_tape_in_edge() {
    if (VIA_IFR & IFR_CB1) {
        VIA_IFR = IFR_CB1;
        return 1;
    }
    return 0;
}
