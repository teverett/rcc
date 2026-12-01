// Z80 8-bit arithmetic/logic group on z80-python: ADD/ADC/SUB/SBC/AND/XOR/OR/CP with a register,
// an immediate, (HL), (IX+d) and (IY+d), INC/DEC of a register, (HL), (IX+d) and (IY+d), and the
// flags each leaves (carry, zero, sign, parity/overflow). One point per check.
// EXPECT: 14
unsigned char v[14];
unsigned char mem[4] = {0x10, 0x20, 0x30, 0x40};

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld a, 0xF0
        ld b, 0x20
        add a, b
        ld [g_v], a
        ld a, 0
        adc a, 5
        ld [g_v+1], a
        ld hl, g_mem
        ld a, 0x45
        sub m
        ld [g_v+2], a
        ld a, 0x10
        scf
        sbc a, [hl]
        ld [g_v+3], a
        ld a, 0xF3
        and 0x3C
        ld [g_v+4], a
        ld a, 0xF3
        ld c, 0xFF
        xor c
        ld [g_v+5], a
        ld a, 0x81
        or 0x18
        ld [g_v+6], a
        ld a, 0x30
        ld iy, g_mem
        cp [iy+2]
        ld a, 0
        jr nz, alu_ne
        ld a, 1
alu_ne:
        ld [g_v+7], a
        push ix
        ld ix, g_mem+2
        ld a, 1
        add a, [ix-1]
        adc a, [ix+1]
        ld [g_v+8], a
        inc [ix+0]
        dec [iy+3]
        pop ix
        inc [hl]
        ld d, 0xFF
        inc d
        ld a, d
        ld [g_v+9], a
        ld a, 0x7F
        add a, 1
        ld a, 0
        jp pe, alu_ov
        ld a, 0xEE
alu_ov:
        ld [g_v+10], a
        ld a, 0x80
        cp 0x81
        ld a, 0
        jp p, alu_pos
        ld a, 1
alu_pos:
        ld [g_v+11], a
        ld a, 0x03
        or a
        ld a, 0
        jp po, alu_odd
        ld a, 1
alu_odd:
        ld [g_v+12], a
        ld e, 1
        dec e
        ld a, 9
        jr nz, alu_nz
        ld a, 7
alu_nz:
        ld [g_v+13], a
    }
#endif
    ok = ok + (v[0] == 0x10);
    ok = ok + (v[1] == 6);
    ok = ok + (v[2] == 0x35);
    ok = ok + (v[3] == 0xFF);
    ok = ok + (v[4] == 0x30);
    ok = ok + (v[5] == 0x0C);
    ok = ok + (v[6] == 0x99);
    ok = ok + (v[7] == 1);
    ok = ok + (v[8] == 0x61);
    ok = ok + (mem[0] == 0x11 && mem[2] == 0x31 && mem[3] == 0x3F);
    ok = ok + (v[9] == 0);
    ok = ok + (v[10] == 0);
    ok = ok + (v[11] == 1);
    ok = ok + (v[12] == 1 && v[13] == 7);
    return ok;
}
