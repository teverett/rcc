// Z80 block transfer and search on z80-python: LDI, LDIR, LDD, LDDR, CPI, CPIR, CPD, CPDR.
// One point per check.
// EXPECT: 9
unsigned char src[6] = {1, 2, 3, 4, 5, 6};
unsigned char dst[6];
unsigned char back[6];
int w1;
int w2;
unsigned w3;
int w4;
unsigned char v1;

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld hl, g_src
        ld de, g_dst
        ld bc, 6
        ldir
        ld [g_w1], bc
        ld hl, g_src+5
        ld de, g_back+5
        ld bc, 5
        lddr
        ld hl, g_src
        ld de, g_back
        ld bc, 1
        ldi
        ld hl, g_src+2
        ld de, g_dst+5
        ld bc, 2
        ldd
        ld [g_w2], bc
        ld hl, g_src
        ld bc, 6
        ld a, 4
        cpir
        ld [g_w3], hl
        ld hl, g_src+5
        ld bc, 6
        ld a, 2
        cpdr
        ld [g_w4], bc
        ld hl, g_src
        ld bc, 6
        ld a, 1
        cpi
        ld a, 0
        jr nz, blk_no
        ld a, 1
blk_no:
        ld [g_v1], a
        ld hl, g_src+1
        ld bc, 1
        ld a, 9
        cpd
        jp pe, blk_bad
        ld a, [g_v1]
        add a, 1
        ld [g_v1], a
blk_bad:
        nop
    }
#endif
    ok = ok + (dst[0] == 1 && dst[4] == 5);
    ok = ok + (w1 == 0);
    ok = ok + (back[1] == 2 && back[5] == 6);
    ok = ok + (back[0] == 1);
    ok = ok + (dst[5] == 3);
    ok = ok + (w2 == 1);
    ok = ok + (w3 == (unsigned)&src[4]);
    ok = ok + (w4 == 1);
    ok = ok + (v1 == 2);
    return ok;
}
