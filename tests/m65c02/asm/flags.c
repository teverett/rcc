// W65C02S: CLC/SEC/CLI/SEI/CLD/SED/CLV.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m65c02.txt).
// EXPECT_BYTES: 0x18 0x38 0x58 0x78 0xD8 0xF8 0xB8
int main() {
#if defined(__65C02__)
    asm {
        clc
        sec
        cli
        sei
        cld
        sed
        clv
    }
#endif
    return 0;
}
