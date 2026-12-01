// 8080 EI, DI, HLT, NOP.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0xFB 0xF3 0x76 0x00
int main() {
#if defined(__8080__)
    asm {
        ei
        di
        hlt
        nop
    }
#endif
    return 0;
}
