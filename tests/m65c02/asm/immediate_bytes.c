// W65C02S: the low byte (`ldai`) and high byte (`ldai_hi`) of 16-bit immediate values.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/m65c02.txt).
// EXPECT_BYTES: 0xA9 0x34 0xA9 0x12 0xA2 0x12 0xA0 0x12 0x69 0xFF 0x69 0xFE 0xC9 0x12 0x89 0x80
// EXPECT_BYTES: 0xA9 0xFF 0xA9 0xFF 0xA9 0x00 0xA9 0x00
int main() {
#if defined(__65C02__)
    asm {
        ldai 0x1234
        ldai_hi 0x1234
        ldxi_hi 0x1234
        ldyi_hi 0x1234
        adci_hi 65534
        adci 65534
        cmpi_hi 0x1234
        biti_hi 0x8000
        ldai -1
        ldai_hi -2
        ldai -32768
        ldai 0
    }
#endif
    return 0;
}
