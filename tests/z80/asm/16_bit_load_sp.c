// Z80 16-bit load: LD SP,HL F9 / LD SP,IX DD F9 / LD SP,IY FD F9.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xF9 0xDD 0xF9 0xFD 0xF9
int main() {
#if defined(__Z80__)
    asm {
        ld sp, hl
        ld sp, ix
        ld sp, iy
    }
#endif
    return 0;
}
