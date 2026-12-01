// Z80 Spelling: mnemonics and register names are case-insensitive.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x78 0xDD 0x7E 0x05 0x08 0xDD 0x7E 0x05
int main() {
#if defined(__Z80__)
    asm {
        LD A, B
        Ld A, [IX+5]
        EX AF, AF'
        ld a, [ix+2+3]
    }
#endif
    return 0;
}
