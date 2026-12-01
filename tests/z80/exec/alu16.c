// Z80 16-bit arithmetic on z80-python: ADD HL,ss, ADC HL,ss, SBC HL,ss, ADD IX,pp, ADD IY,rr,
// INC/DEC of BC DE HL SP IX IY. One point per check.
// EXPECT: 9
unsigned w[9];

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld hl, 0x1000
        ld bc, 0x0234
        add hl, bc
        ld [g_w], hl
        ld hl, 0xFFFF
        ld de, 1
        add hl, de
        ld hl, 0x0100
        adc hl, de
        ld [g_w+2], hl
        ld hl, 0x0100
        ld de, 0x0001
        scf
        sbc hl, de
        ld [g_w+4], hl
        ld hl, 0x4000
        add hl, hl
        ld [g_w+6], hl
        push ix
        ld ix, 0x0101
        add ix, ix
        ld bc, 0x0010
        add ix, bc
        ld [g_w+8], ix
        pop ix
        ld iy, 0x2000
        ld de, 0x0300
        add iy, de
        add iy, iy
        ld [g_w+10], iy
        ld bc, 0xFFFF
        inc bc
        ld de, 0
        dec de
        ld [g_w+12], bc
        ld [g_w+14], de
        inc iy
        dec iy
        dec iy
        inc hl
        dec hl
        dec hl
        ld [g_w+16], hl
        ld hl, 0
        sbc hl, sp
        jp p, a16_skip
        ld hl, [g_w+16]
        inc hl
        ld [g_w+16], hl
a16_skip:
        inc sp
        dec sp
    }
#endif
    ok = ok + (w[0] == 0x1234);
    ok = ok + (w[1] == 0x0102);
    ok = ok + (w[2] == 0x00FE);
    ok = ok + (w[3] == 0x8000u);
    ok = ok + (w[4] == 0x0212);
    ok = ok + (w[5] == 0x4600);
    ok = ok + (w[6] == 0);
    ok = ok + (w[7] == 0xFFFFu);
    ok = ok + (w[8] == 0x7FFF);
    return ok;
}
