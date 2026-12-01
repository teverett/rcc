// MCS-51 INC/DEC in every addressing mode, INC DPTR, MUL AB, DIV AB, DA A.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/mcs51.txt).
// EXPECT_BYTES: 0x04 0x05 0x45 0x06 0x07 0x08 0x09 0x0A 0x0B 0x0C 0x0D 0x0E 0x0F 0x14 0x15 0x45 0x16 0x17 0x18 0x19 0x1A 0x1B 0x1C 0x1D
// EXPECT_BYTES: 0x1E 0x1F 0xA3 0xA4 0x84 0xD4
int main() {
#if defined(__MCS51__)
    asm {
        inc a
        inc 0x45
        inc @r0
        inc @r1
        inc r0
        inc r1
        inc r2
        inc r3
        inc r4
        inc r5
        inc r6
        inc r7
        dec a
        dec 0x45
        dec @r0
        dec @r1
        dec r0
        dec r1
        dec r2
        dec r3
        dec r4
        dec r5
        dec r6
        dec r7
        inc dptr
        mul ab
        div ab
        da a
    }
#endif
    return 0;
}
