// 8080 DAA, RLC/RRC/RAL/RAR, CMA, STC, CMC.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x27 0x07 0x0F 0x17 0x1F 0x2F 0x37 0x3F
int main() {
#if defined(__8080__)
    asm {
        daa
        rlc
        rrc
        ral
        rar
        cma
        stc
        cmc
    }
#endif
    return 0;
}
