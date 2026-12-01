// Z80 8-bit load group on z80-python: LD r,r', LD r,n, LD r,(HL), LD (HL),r, LD (HL),n,
// LD A,(BC)/(DE)/(nn), LD (BC)/(DE)/(nn),A, LD I,A / LD A,I, LD R,A. One point per check.
// EXPECT: 9
unsigned char v1;
unsigned char v2;
unsigned char v3;
unsigned char v4;
unsigned char v5;
unsigned char cell[4];

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld b, 0x11
        ld c, b
        ld d, c
        ld e, d
        ld h, e
        ld l, h
        ld a, l
        inc a
        ld [g_v1], a
        ld hl, g_cell
        ld m, 0x5A
        ld b, m
        ld a, b
        ld [g_v2], a
        ld [hl], 0x3C
        inc hl
        ld e, 0x77
        ld [hl], e
        ld bc, g_cell
        ld a, [bc]
        ld de, g_cell+1
        add a, 1
        ld [de], a
        ld a, [de]
        ld [g_v3], a
        ld a, [g_cell+1]
        ld [g_cell+2], a
        ld a, 0x42
        ld i, a
        ld a, 0
        ld a, i
        ld [g_v4], a
        ld a, 0x80
        ld r, a
        ld a, r
        and 0x80
        ld [g_v5], a
    }
#endif
    ok = ok + (v1 == 0x12);
    ok = ok + (v2 == 0x5A);
    ok = ok + (cell[0] == 0x3C);
    ok = ok + (v3 == 0x3D);
    ok = ok + (cell[1] == 0x3D);
    ok = ok + (cell[2] == 0x3D);
    ok = ok + (v4 == 0x42);
    ok = ok + (v5 == 0x80);
    ok = ok + (cell[3] == 0);
    return ok;
}
