// and, or, xor (register and immediate sources) and not, on negative values too, so every bit
// pattern is two's complement. Each check in main() contributes one result bit.
// EXPECT_BYTES: 02 00 01 F0 F0 00 00 0A 00 01 3C 3C 00 00
// EXPECT_BYTES: 02 01 01 00 0F 00 00 02 02 01 F0 00 00 00 0B 01 00 02
// EXPECT_BYTES: 02 00 01 FF FF FF FF 0C 00 01 55 00 00 00
// EXPECT_BYTES: 02 02 01 F8 FF FF FF 0D 02
// EXPECT_BYTES: 02 01 01 F8 FF FF FF 02 00 01 FF 00 00 00 0A 01 00 00
// EXPECT_BYTES: 02 00 01 06 00 00 00 02 02 01 03 00 00 00 0C 00 00 02 0B 00 01 00 01 00 00
// EXPECT: 63
int r0, r1, r2, r3, r4, r5;
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 0xF0F0
        and a, 0x3C3C
        st [G_r0], a
        mov c, 0x0F00
        mov b, 0x00F0
        or c, b
        st [G_r1], c
        mov a, -1
        xor a, 0x55
        st [G_r2], a
        mov b, -8
        not b
        st [G_r3], b
        mov c, -8
        mov a, 0xFF
        and c, a
        st [G_r4], c
        mov a, 6
        mov b, 3
        xor a, b
        or a, 0x100
        st [G_r5], a
    }
#endif
    return (r0 == 0x3030) + (r1 == 0x0FF0) * 2 + (r2 == -86) * 4 + (r3 == 7) * 8 + (r4 == 0xF8) * 16 +
           (r5 == 0x105) * 32;
}
