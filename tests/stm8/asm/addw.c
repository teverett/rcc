// STM8 ADDW: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x1C 0x12 0x34 0x72 0xBB 0x12 0x34 0x72 0xFB 0x10 0x72 0xA9 0x12 0x34 0x72 0xB9
// EXPECT_BYTES: 0x12 0x34 0x72 0xF9 0x10 0x5B 0x55
int main() {
#if defined(__STM8__)
    asm {
            addw x,#$1234
            addw x,$1234
            addw x,($10,sp)
            addw y,#$1234
            addw y,$1234
            addw y,($10,sp)
            addw sp,#$55
    }
#endif
    return 0;
}
