// STM8 SWAP: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x4E 0x3E 0x10 0x72 0x5E 0x12 0x34 0x7E 0x6E 0x10 0x72 0x4E 0x12 0x34 0x90 0x7E
// EXPECT_BYTES: 0x90 0x6E 0x10 0x90 0x4E 0x12 0x34 0x0E 0x10 0x92 0x3E 0x10 0x72 0x3E 0x12 0x34
// EXPECT_BYTES: 0x92 0x6E 0x10 0x72 0x6E 0x12 0x34 0x91 0x6E 0x10
int main() {
#if defined(__STM8__)
    asm {
            swap a
            swap $10
            swap $1234
            swap (x)
            swap ($10,x)
            swap ($1234,x)
            swap (y)
            swap ($10,y)
            swap ($1234,y)
            swap ($10,sp)
            swap [$10.w]
            swap [$1234.w]
            swap ([$10.w],x)
            swap ([$1234.w],x)
            swap ([$10.w],y)
    }
#endif
    return 0;
}
