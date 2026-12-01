// Z80 16-bit load group on z80-python: LD dd,nn, LD IX/IY,nn, LD HL/dd/IX/IY,(nn) and the
// matching stores, LD SP,HL/IX/IY, PUSH/POP of BC DE HL AF IX IY. One point per check.
// EXPECT: 10
int w1;
int w2;
int w3;
int w4;
int w5;
int w6;
unsigned w7;
int w8;
int w9;
int w10;
int saved_sp;

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld bc, 0x1234
        ld [g_w1], bc
        ld de, [g_w1]
        inc de
        ld [g_w2], de
        ld hl, [g_w2]
        inc hl
        ld [g_w3], hl
        push ix
        ld ix, 0x2000
        ld iy, [g_w3]
        inc iy
        ld [g_w4], iy
        ld [g_w5], ix
        ld ix, [g_w4]
        ld [g_w6], ix
        pop ix
        ld [g_saved_sp], sp
        ld hl, 0x7F00
        ld sp, hl
        ld de, 0xBEEF
        push de
        pop bc
        ld [g_w7], bc
        ld sp, [g_saved_sp]
        ld iy, 0
        add iy, sp
        ld hl, 0x7F00
        ld sp, hl
        ld sp, iy
        ld [g_w8], sp
        push ix
        pop hl
        ld ix, 0x7E00
        ld sp, ix
        ld [g_w9], sp
        ld sp, [g_saved_sp]
        push hl
        pop ix
        ld a, 0x99
        scf
        push af
        pop hl
        ld [g_w10], hl
    }
#endif
    ok = ok + (w1 == 0x1234);
    ok = ok + (w2 == 0x1235);
    ok = ok + (w3 == 0x1236);
    ok = ok + (w4 == 0x1237);
    ok = ok + (w5 == 0x2000);
    ok = ok + (w6 == 0x1237);
    ok = ok + (w7 == 0xBEEFu);
    ok = ok + (w8 == saved_sp);
    ok = ok + (w9 == 0x7E00);
    ok = ok + ((w10 >> 8 & 0xFF) == 0x99 && (w10 & 1) == 1);
    return ok;
}
