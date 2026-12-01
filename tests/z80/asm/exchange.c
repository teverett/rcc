// Z80 Exchange: EX DE,HL / EX AF,AF' / EXX / EX (SP),HL/IX/IY.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xEB 0x08 0xD9 0xE3 0xDD 0xE3 0xFD 0xE3
int main() {
#if defined(__Z80__)
    asm {
        ex de, hl
        ex af, af'
        exx
        ex [sp], hl
        ex [sp], ix
        ex [sp], iy
    }
#endif
    return 0;
}
