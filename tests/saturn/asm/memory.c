// ld/st (32-bit), ldb/stb (8-bit) and ldh/sth (16-bit) through every address form: an absolute
// label, label+displacement, a base register, base+displacement, base-displacement and
// displacement+base, with register and immediate store sources. The narrow loads zero-extend
// and the narrow stores leave the neighbouring bytes alone. Each check in main() contributes
// one result bit.
// EXPECT_BYTES: 02 02 01 4D 00 00 00 04 01 08 00 00 00 00 02 04 01 0C 00 00 00 01 FF FF FF FF
// EXPECT: 1023
int w[4];
unsigned char bytes[4] = {1, 2, 3, 4};
unsigned short halves[3] = {0x1111, 0x2222, 0x3333};
int r0, r1, r2, r3, r4, r5;
int main() {
#if defined(__SATURN__)
    asm {
        st [G_w], 0x11223344
        mov a, -5
        st [G_w+4], a
        mov c, G_w
        mov b, 77
        st [c+8], b
        st [12+c], -1
        ld a, [G_w+4]
        st [G_r0], a
        mov b, G_w+12
        ld c, [b-4]
        st [G_r1], c
        ld a, [b]
        st [G_r2], a
        mov c, G_bytes
        stb [c+1], 0x1FF
        ldb a, [G_bytes+1]
        st [G_r3], a
        mov a, 0x80
        stb [G_bytes+3], a
        ldb b, [c+3]
        st [G_r4], b
        mov b, G_halves
        sth [b+2], 0xFFFF8000
        ldh a, [G_halves+2]
        st [G_r5], a
        mov a, 0xABCD1234
        sth [G_halves], a
    }
#endif
    return (w[0] == 0x11223344) + (r0 == -5) * 2 + (r1 == 77) * 4 + (r2 == -1) * 8 + (r3 == 0xFF) * 16 +
           (bytes[0] == 1 && bytes[2] == 3) * 32 + (r4 == 0x80) * 64 + (r5 == 0x8000) * 128 +
           (halves[0] == 0x1234) * 256 + (halves[1] == 0x8000 && halves[2] == 0x3333) * 512;
}
