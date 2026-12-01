// MCS-51 CLR/SETB/CPL on C and bits, ANL/ORL C,bit and C,/bit, MOV C,bit and bit,C.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/mcs51.txt).
// EXPECT_BYTES: 0xC3 0xC2 0x2C 0xD3 0xD2 0x2C 0xB3 0xB2 0x2C 0x82 0x2C 0xB0 0x2C 0x72 0x2C 0xA0 0x2C 0xA2 0x2C 0x92 0x2C
int main() {
#if defined(__MCS51__)
    asm {
        clr c
        clr 0x2c
        setb c
        setb 0x2c
        cpl c
        cpl 0x2c
        anl c, 0x2c
        anl c, /0x2c
        orl c, 0x2c
        orl c, /0x2c
        mov c, 0x2c
        mov 0x2c, c
    }
#endif
    return 0;
}
