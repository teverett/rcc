// W65C02S: NOP, WAI and STP.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m65c02.txt).
// EXPECT_BYTES: 0xEA 0xCB 0xDB
int main() {
#if defined(__65C02__)
    asm {
        nop
        wai
        stp
    }
#endif
    return 0;
}
