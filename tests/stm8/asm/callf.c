// STM8 CALLF: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x8D 0x35 0xAA 0x00 0x92 0x8D 0x56 0x78
int main() {
#if defined(__STM8__)
    asm {
            callf $35AA00
            callf [$5678.e]
    }
#endif
    return 0;
}
