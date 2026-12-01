// STM8 SUBW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x1D 0x12 0x34 0x72 0xB0 0x12 0x34 0x72 0xF0 0x10 0x72 0xA2 0x12 0x34 0x72 0xB2
// EXPECT_BYTES: 0x12 0x34 0x72 0xF2 0x10
int main() {
#if defined(__STM8__)
    asm {
            subw x,#$1234
            subw x,$1234
            subw x,($10,sp)
            subw y,#$1234
            subw y,$1234
            subw y,($10,sp)
    }
#endif
    return 0;
}
