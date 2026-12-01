// SETHI (constant and %hi of a constant), NOP and UNIMP.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/sparc.txt).
// EXPECT_WORDS: 0x11000000 0x233fffff 0x03048d15 0x01000000 0x00000000 0x003fffff
int main() {
#if defined(__SPARC__)
    asm {
        sethi 0,%o0
        sethi 0x3FFFFF,%l1
        sethi %hi(0x12345678),%g1
        nop
        unimp 0
        unimp 0x3FFFFF
    }
#endif
    return 0;
}
