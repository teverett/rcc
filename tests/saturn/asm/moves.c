// mov between every register pair class and from an immediate (positive, negative, 32-bit
// all-ones, a label address), and clr. Each check in main() contributes one result bit.
// EXPECT_BYTES: 02 00 01 78 56 34 12 02 01 00 00 02 02 00 01
// EXPECT_BYTES: 04 01 00 00 00 00 01 63 00 00 00 02 00 01 01 00 00 00 01 00
// EXPECT_BYTES: 02 01 00 03 02 02 00 04 02 04 00 01 02 00 00 04
// EXPECT_BYTES: 06 00 00 01 02 04 00 02
// EXPECT_BYTES: 02 00 00 03 06 00 00 01
// EXPECT: 127
int r0, r1, r2, r3, r4 = 5, r5, r6;
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 0x12345678
        mov c, a
        mov b, c
        st [G_r0], b
        mov a, -7
        st [G_r1], a
        mov b, 4294967295
        st [G_r2], b
        mov c, G_r3
        st [c], 99
        mov a, 1
        clr a
        st [G_r4], a
        mov c, d0
        mov b, d1
        mov d1, c
        mov a, d1
        sub a, c
        mov d1, b
        st [G_r5], a
        mov a, d0
        sub a, c
        st [G_r6], a
    }
#endif
    return (r0 == 0x12345678) + (r1 == -7) * 2 + (r2 == -1) * 4 + (r3 == 99) * 8 + (r4 == 0) * 16 +
           (r5 == 0) * 32 + (r6 == 0) * 64;
}
