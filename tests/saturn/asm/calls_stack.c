// goto, gosbvl/rtn, jmpr and gosbvlr (through a register), push of a register and of an
// immediate, and pop into a, b, c and d1 (d1 restored afterwards), leaving d0 balanced. Each
// check in main() contributes one result bit.
// EXPECT_BYTES: 05 01 01 0A 00 00 00 14
// EXPECT_BYTES: 01 01 22 00
// EXPECT_BYTES: 02 00 00 03 1F 01 CD AB 00 00 1F 00 00 20 02
// EXPECT_BYTES: 20 01
// EXPECT_BYTES: 02 02 00 04 1F 01 FE FF FF FF 20 04 02 00 00 04
// EXPECT_BYTES: 02 04 00 02 09 00 1F 01 07 00 00 00 20 01
// EXPECT_BYTES: 05 00 00 01
// EXPECT: 63
int r0, r1, r2, r3, r4, r5;
int main() {
#if defined(__SATURN__)
    asm {
        goto start
sub1:
        add c, 10
        rtn
start:
        mov c, 1
        gosbvl sub1
        gosbvl sub1
        st [G_r0], c
        mov a, sub1
        clr c
        gosbvlr a
        st [G_r1], c
        mov b, there
        jmpr b
        st [G_r2], 1
there:
        mov a, d0
        push 0xABCD
        push a
        pop b
        pop c
        st [G_r3], c
        sub a, b
        st [G_r4], a
        mov b, d1
        push -2
        pop d1
        mov a, d1
        mov d1, b
        neg a
        push 7
        pop c
        add a, c
        st [G_r5], a
    }
#endif
    return (r0 == 21) + (r1 == 10) * 2 + (r2 == 0) * 4 + (r3 == 0xABCD) * 8 + (r4 == 0) * 16 + (r5 == 9) * 32;
}
