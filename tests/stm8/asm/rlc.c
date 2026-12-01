// STM8 RLC: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x49 0x39 0x10 0x72 0x59 0x12 0x34 0x79 0x69 0x10 0x72 0x49 0x12 0x34 0x90 0x79
// EXPECT_BYTES: 0x90 0x69 0x10 0x90 0x49 0x12 0x34 0x09 0x10 0x92 0x39 0x10 0x72 0x39 0x12 0x34
// EXPECT_BYTES: 0x92 0x69 0x10 0x72 0x69 0x12 0x34 0x91 0x69 0x10
int main() {
#if defined(__STM8__)
    asm {
            rlc a
            rlc $10
            rlc $1234
            rlc (x)
            rlc ($10,x)
            rlc ($1234,x)
            rlc (y)
            rlc ($10,y)
            rlc ($1234,y)
            rlc ($10,sp)
            rlc [$10.w]
            rlc [$1234.w]
            rlc ([$10.w],x)
            rlc ([$1234.w],x)
            rlc ([$10.w],y)
    }
#endif
    return 0;
}
