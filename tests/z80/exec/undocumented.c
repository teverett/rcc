// The undocumented Z80 instructions rcc accepts, on z80-python: LD/INC/DEC/ALU with the index
// register halves IXH, IXL, IYH, IYL, SLL, IN F,(C) (flags only) and OUT (C),0. One point per check.
// EXPECT: 7
unsigned char v[7];
int w;

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld iy, 0x1234
        ld a, iyh
        ld [g_v], a
        ld b, iyl
        ld iyh, b
        ld [g_w], iy
        push ix
        ld ix, 0
        ld ixh, 0x40
        ld ixl, 0x02
        inc ixl
        dec ixh
        ld a, ixl
        add a, ixh
        sub iyl
        ld [g_v+1], a
        ld a, 0xFF
        and ixh
        or iyh
        xor ixl
        cp iyl
        ld [g_v+2], a
        ld a, 1
        scf
        adc a, ixl
        scf
        sbc a, ixh
        ld [g_v+3], a
        ld ixh, ixl
        ld e, ixh
        pop ix
        ld a, e
        ld [g_v+4], a
        ld d, 0x80
        sll d
        ld a, d
        ld [g_v+5], a
        ld c, 0x12
        ld a, 9
        out [c], a
        out [c], 0
        in f, [c]
        ld a, 1
        jr z, und_zero
        ld a, 0
und_zero:
        ld [g_v+6], a
    }
#endif
    ok = ok + (v[0] == 0x12);
    ok = ok + (w == 0x3434);
    ok = ok + (v[1] == 0x03 + 0x3F - 0x34);
    ok = ok + (v[2] == ((0xFF & 0x3F | 0x34) ^ 0x03));
    ok = ok + (v[3] == ((1 + 0x03 + 1 - 0x3F - 1) & 0xFF));
    ok = ok + (v[4] == 0x03);
    ok = ok + (v[5] == 0x01 && v[6] == 1);
    return ok;
}
