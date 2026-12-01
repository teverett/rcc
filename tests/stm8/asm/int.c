// STM8 INT: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x82 0x35 0xAA 0x00
int main() {
#if defined(__STM8__)
    asm {
            int $35AA00
    }
#endif
    return 0;
}
