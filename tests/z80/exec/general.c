// Z80 general-purpose arithmetic and CPU control on z80-python: DAA after ADD and SUB, CPL, NEG,
// SCF, CCF, and EI/DI observed through LD A,I copying IFF2 into the P/V flag. One point per check.
// EXPECT: 8
unsigned char v[8];

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        ld a, 0x38
        add a, 0x45
        daa
        ld [g_v], a
        ld a, 0x42
        sub 0x15
        daa
        ld [g_v+1], a
        ld a, 0x5A
        cpl
        ld [g_v+2], a
        ld a, 3
        neg
        ld [g_v+3], a
        scf
        ld a, 0
        adc a, 0
        ld [g_v+4], a
        scf
        ccf
        ld a, 0
        adc a, 0
        ld [g_v+5], a
        ei
        ld a, i
        ld a, 1
        jp pe, gen_ei
        ld a, 0
gen_ei:
        ld [g_v+6], a
        di
        ld a, i
        ld a, 1
        jp po, gen_di
        ld a, 0
gen_di:
        ld [g_v+7], a
        nop
    }
#endif
    ok = ok + (v[0] == 0x83);
    ok = ok + (v[1] == 0x27);
    ok = ok + (v[2] == 0xA5);
    ok = ok + (v[3] == 0xFD);
    ok = ok + (v[4] == 1);
    ok = ok + (v[5] == 0);
    ok = ok + (v[6] == 1);
    ok = ok + (v[7] == 1);
    return ok;
}
