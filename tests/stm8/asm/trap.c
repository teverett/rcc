// STM8 TRAP: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x83
int main() {
#if defined(__STM8__)
    asm {
            trap
    }
#endif
    return 0;
}
