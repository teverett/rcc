// Z80 interrupt control on z80-python: IM 0/1/2 leave execution undisturbed, and EI/DI are
// observed through LD A,I, which copies IFF2 into the P/V flag. HALT is checked by byte comparison
// (tests/z80/asm/control.c), since nothing here raises the interrupt that would end it.
// One point per check.
// EXPECT: 3
unsigned char v[3];

int main() {
    int ok = 0;
#if defined(__Z80__)
    asm {
        im 2
        im 1
        im 0
        di
        ei
        ld a, i
        ld a, 0
        jp po, int_off
        ld a, 1
int_off:
        ld [g_v], a
        di
        ld a, i
        ld a, 0
        jp pe, int_on
        ld a, 1
int_on:
        ld [g_v+1], a
        nop
        ld a, 0x2A
        ld [g_v+2], a
    }
#endif
    ok = ok + (v[0] == 1);
    ok = ok + (v[1] == 1);
    ok = ok + (v[2] == 0x2A);
    return ok;
}
