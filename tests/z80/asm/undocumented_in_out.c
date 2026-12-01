// Z80 Undocumented: IN F,(C) ED 70 (sets flags, discards the byte) and OUT (C),0 ED 71 (Young 3.4).
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0xED 0x70 0xED 0x71
int main() {
#if defined(__Z80__)
    asm {
        in f, [c]
        out [c], 0
    }
#endif
    return 0;
}
