// STM8 MOV: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x35 0xAA 0x12 0x34 0x45 0x10 0x80 0x55 0x12 0x34 0x80 0x00
int main() {
#if defined(__STM8__)
    asm {
            mov $1234,#$AA
            mov $80,$10
            mov $8000,$1234
    }
#endif
    return 0;
}
