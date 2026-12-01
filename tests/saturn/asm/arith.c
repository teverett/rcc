// add, sub, inc, dec, neg with register and immediate sources, including 32-bit wraparound.
// Each check in main() contributes one result bit.
// EXPECT_BYTES: 02 00 01 28 00 00 00 02 01 01 02 00 00 00 05 00 00 01
// EXPECT_BYTES: 02 02 01 FF FF FF 7F 07 02
// EXPECT_BYTES: 02 01 01 64 00 00 00 06 01 01 3A 00 00 00
// EXPECT_BYTES: 02 00 01 05 00 00 00 02 02 01 09 00 00 00 06 00 00 02
// EXPECT_BYTES: 01 01 08 01
// EXPECT_BYTES: 02 00 01 11 00 00 00 09 00
// EXPECT_BYTES: 02 02 01 00 00 00 80 09 02 05 02 01 FF FF FF FF
// EXPECT: 255
int r0, r1, r2, r3, r4, r5, r6, r7;
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 40
        mov c, 2
        add a, c
        st [G_r0], a
        add a, -50
        st [G_r1], a
        mov b, 0x7FFFFFFF
        inc b
        st [G_r2], b
        mov c, 100
        sub c, 58
        st [G_r3], c
        mov a, 5
        mov b, 9
        sub a, b
        st [G_r4], a
        clr c
        dec c
        st [G_r5], c
        mov a, 17
        neg a
        st [G_r6], a
        mov b, 0x80000000
        neg b
        add b, 0xFFFFFFFF
        st [G_r7], b
    }
#endif
    return (r0 == 42) + (r1 == -8) * 2 + (r2 == (int)0x80000000) * 4 + (r3 == 42) * 8 + (r4 == -4) * 16 +
           (r5 == -1) * 32 + (r6 == -17) * 64 + (r7 == 0x7FFFFFFF) * 128;
}
