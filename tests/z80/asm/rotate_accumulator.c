// Z80 Rotate accumulator: RLCA 07, RLA 17, RRCA 0F, RRA 1F; RLD ED 6F, RRD ED 67.
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x07 0x17 0x0F 0x1F 0xED 0x6F 0xED 0x67
int main() {
#if defined(__Z80__)
    asm {
        rlca
        rla
        rrca
        rra
        rld
        rrd
    }
#endif
    return 0;
}
