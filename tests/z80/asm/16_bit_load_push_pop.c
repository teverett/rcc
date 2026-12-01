// Z80 16-bit load: PUSH qq = 11 qq0 101, POP qq = 11 qq0 001; PUSH/POP IX/IY = DD/FD E5/E1.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xC5 0xC1 0xD5 0xD1 0xE5 0xE1 0xF5 0xF1 0xDD 0xE5 0xDD 0xE1 0xFD 0xE5 0xFD 0xE1
int main() {
#if defined(__Z80__)
    asm {
        push bc
        pop bc
        push de
        pop de
        push hl
        pop hl
        push af
        pop af
        push ix
        pop ix
        push iy
        pop iy
    }
#endif
    return 0;
}
