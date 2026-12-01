// STM8 SWAPW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x5E 0x90 0x5E
int main() {
#if defined(__STM8__)
    asm {
            swapw x
            swapw y
    }
#endif
    return 0;
}
