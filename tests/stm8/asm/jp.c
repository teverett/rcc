// STM8 JP: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xCC 0x12 0x34 0xFC 0xEC 0x10 0xDC 0x12 0x34 0x90 0xFC 0x90 0xEC 0x10 0x90 0xDC
// EXPECT_BYTES: 0x12 0x34 0x92 0xCC 0x10 0x72 0xCC 0x12 0x34 0x92 0xDC 0x10 0x72 0xDC 0x12 0x34
// EXPECT_BYTES: 0x91 0xDC 0x10
int main() {
#if defined(__STM8__)
    asm {
            jp $1234
            jp (x)
            jp ($10,x)
            jp ($1234,x)
            jp (y)
            jp ($10,y)
            jp ($1234,y)
            jp [$10.w]
            jp [$1234.w]
            jp ([$10.w],x)
            jp ([$1234.w],x)
            jp ([$10.w],y)
    }
#endif
    return 0;
}
