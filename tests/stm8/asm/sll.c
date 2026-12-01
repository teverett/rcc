// STM8 SLL: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x48 0x38 0x10 0x72 0x58 0x12 0x34 0x78 0x68 0x10 0x72 0x48 0x12 0x34 0x90 0x78
// EXPECT_BYTES: 0x90 0x68 0x10 0x90 0x48 0x12 0x34 0x08 0x10 0x92 0x38 0x10 0x72 0x38 0x12 0x34
// EXPECT_BYTES: 0x92 0x68 0x10 0x72 0x68 0x12 0x34 0x91 0x68 0x10
int main() {
#if defined(__STM8__)
    asm {
            sll a
            sll $10
            sll $1234
            sll (x)
            sll ($10,x)
            sll ($1234,x)
            sll (y)
            sll ($10,y)
            sll ($1234,y)
            sll ($10,sp)
            sll [$10.w]
            sll [$1234.w]
            sll ([$10.w],x)
            sll ([$1234.w],x)
            sll ([$10.w],y)
    }
#endif
    return 0;
}
