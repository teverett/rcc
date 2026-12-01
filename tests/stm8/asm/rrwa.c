// STM8 RRWA: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x01 0x90 0x01
int main() {
#if defined(__STM8__)
    asm {
            rrwa x
            rrwa y
    }
#endif
    return 0;
}
