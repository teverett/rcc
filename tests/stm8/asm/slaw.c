// STM8 SLAW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x58 0x90 0x58
int main() {
#if defined(__STM8__)
    asm {
            slaw x
            slaw y
    }
#endif
    return 0;
}
