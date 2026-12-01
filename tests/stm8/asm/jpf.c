// STM8 JPF: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xAC 0x35 0xAA 0x00 0x92 0xAC 0x56 0x78
int main() {
#if defined(__STM8__)
    asm {
            jpf $35AA00
            jpf [$5678.e]
    }
#endif
    return 0;
}
