// STM8 RET: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x81
int main() {
#if defined(__STM8__)
    asm {
            ret
    }
#endif
    return 0;
}
