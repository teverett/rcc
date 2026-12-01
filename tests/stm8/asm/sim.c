// STM8 SIM: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x9B
int main() {
#if defined(__STM8__)
    asm {
            sim
    }
#endif
    return 0;
}
