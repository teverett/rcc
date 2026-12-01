// Z80 exchange group on z80-python: EX DE,HL, EX AF,AF', EXX (the alternate BC/DE/HL set),
// EX (SP),HL, EX (SP),IX, EX (SP),IY. One point per check.
// EXPECT: 7
int w1;
int w2;
int w3;
unsigned w4;
unsigned w5;
int w6;
unsigned char v1;

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld de, 0x1111
        ld hl, 0x2222
        ex de, hl
        ld [g_w1], hl
        ld a, 0x33
        ex af, af'
        ld a, 0x44
        ex af, af'
        ld [g_v1], a
        ld bc, 0x5555
        exx
        ld bc, 0x6666
        exx
        ld [g_w2], bc
        exx
        ld [g_w3], bc
        exx
        ld hl, 0xAAAA
        push hl
        ld hl, 0xBBBB
        ex [sp], hl
        ld [g_w4], hl
        pop hl
        push hl
        ld iy, 0xCCCC
        ex [sp], iy
        ld [g_w5], iy
        pop hl
        ld [g_w6], hl
        push ix
        push hl
        ld ix, 0x1357
        ex [sp], ix
        pop hl
        pop ix
        ld [g_w6], hl
    }
#endif
    ok = ok + (w1 == 0x1111);
    ok = ok + (v1 == 0x33);
    ok = ok + (w2 == 0x5555);
    ok = ok + (w3 == 0x6666);
    ok = ok + (w4 == 0xAAAAu);
    ok = ok + (w5 == 0xBBBBu);
    ok = ok + (w6 == 0x1357);
    return ok;
}
