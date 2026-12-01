// STM8 RCF: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x98
int main() {
#if defined(__STM8__)
    asm {
            rcf
    }
#endif
    return 0;
}
