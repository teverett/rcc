// STM8 SRAW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x57 0x90 0x57
int main() {
#if defined(__STM8__)
    asm {
            sraw x
            sraw y
    }
#endif
    return 0;
}
