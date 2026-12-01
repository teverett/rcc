// Z80 bit group on z80-python: BIT/SET/RES on a register, (HL), (IX+d) and (IY+d), every bit
// number at least once. One point per check.
// EXPECT: 7
unsigned char v[4];
unsigned char mem[3] = {0x00, 0xFF, 0x00};

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld b, 0
        set 0, b
        set 2, b
        set 4, b
        set 6, b
        ld a, b
        ld [g_v], a
        res 0, a
        res 6, a
        ld [g_v+1], a
        ld c, 0x80
        bit 7, c
        ld a, 0
        jr z, bit_clear
        ld a, 1
bit_clear:
        bit 6, c
        jr nz, bit_wrong
        add a, 1
bit_wrong:
        ld [g_v+2], a
        ld hl, g_mem
        set 1, [hl]
        set 3, m
        push ix
        ld ix, g_mem
        res 5, [ix+1]
        res 7, [ix+1]
        set 7, [ix+2]
        pop ix
        ld iy, g_mem
        bit 1, [iy+1]
        ld a, 0
        jr z, bit_iy
        ld a, 1
bit_iy:
        bit 5, [iy+1]
        jr nz, bit_iy2
        add a, 2
bit_iy2:
        bit 3, [hl]
        jr z, bit_hl
        add a, 4
bit_hl:
        ld [g_v+3], a
    }
#endif
    ok = ok + (v[0] == 0x55);
    ok = ok + (v[1] == 0x14);
    ok = ok + (v[2] == 2);
    ok = ok + (mem[0] == 0x0A);
    ok = ok + (mem[1] == 0x5F);
    ok = ok + (mem[2] == 0x80);
    ok = ok + (v[3] == 7);
    return ok;
}
