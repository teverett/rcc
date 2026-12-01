// STM8 EXG: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x41 0x61 0x31 0x12 0x34
int main() {
#if defined(__STM8__)
    asm {
            exg a,xl
            exg a,yl
            exg a,$1234
    }
#endif
    return 0;
}
