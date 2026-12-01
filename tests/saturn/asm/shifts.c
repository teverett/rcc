// shl, shr (logical) and sar (arithmetic) by an immediate count and by a register, on negative
// values, plus the 0 and 31 count limits. Each check in main() contributes one result bit.
// EXPECT_BYTES: 02 00 01 03 00 00 00 0E 00 01 04 00 00 00
// EXPECT_BYTES: 02 01 01 F0 FF FF FF 0F 01 01 1C 00 00 00
// EXPECT_BYTES: 02 02 01 F0 FF FF FF 10 02 01 02 00 00 00
// EXPECT_BYTES: 02 00 01 01 00 00 00 02 01 01 1F 00 00 00 0E 00 00 01
// EXPECT_BYTES: 02 02 01 00 00 00 80 10 02 01 1F 00 00 00
// EXPECT_BYTES: 02 00 01 00 00 00 80 02 02 01 1F 00 00 00 0F 00 00 02
// EXPECT_BYTES: 02 01 01 39 30 00 00 0E 01 01 00 00 00 00
// EXPECT_BYTES: 02 00 01 9C FF FF FF 02 01 01 03 00 00 00 10 00 00 01
// EXPECT: 255
int r0, r1, r2, r3, r4, r5, r6, r7;
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 3
        shl a, 4
        st [G_r0], a
        mov c, -16
        shr c, 28
        st [G_r1], c
        mov b, -16
        sar b, 2
        st [G_r2], b
        mov a, 1
        mov c, 31
        shl a, c
        st [G_r3], a
        mov b, 0x80000000
        sar b, 31
        st [G_r4], b
        mov a, 0x80000000
        mov b, 31
        shr a, b
        st [G_r5], a
        mov c, 12345
        shl c, 0
        st [G_r6], c
        mov a, -100
        mov c, 3
        sar a, c
        st [G_r7], a
    }
#endif
    return (r0 == 48) + (r1 == 15) * 2 + (r2 == -4) * 4 + (r3 == (int)0x80000000) * 8 + (r4 == -1) * 16 +
           (r5 == 1) * 32 + (r6 == 12345) * 64 + (r7 == -13) * 128;
}
