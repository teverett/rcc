// STM8 WFI: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x8F
int main() {
#if defined(__STM8__)
    asm {
            wfi
    }
#endif
    return 0;
}
