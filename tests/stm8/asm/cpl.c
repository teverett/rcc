// STM8 CPL: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x43 0x33 0x10 0x72 0x53 0x12 0x34 0x73 0x63 0x10 0x72 0x43 0x12 0x34 0x90 0x73
// EXPECT_BYTES: 0x90 0x63 0x10 0x90 0x43 0x12 0x34 0x03 0x10 0x92 0x33 0x10 0x72 0x33 0x12 0x34
// EXPECT_BYTES: 0x92 0x63 0x10 0x72 0x63 0x12 0x34 0x91 0x63 0x10
int main() {
#if defined(__STM8__)
    asm {
            cpl a
            cpl $10
            cpl $1234
            cpl (x)
            cpl ($10,x)
            cpl ($1234,x)
            cpl (y)
            cpl ($10,y)
            cpl ($1234,y)
            cpl ($10,sp)
            cpl [$10.w]
            cpl [$1234.w]
            cpl ([$10.w],x)
            cpl ([$1234.w],x)
            cpl ([$10.w],y)
    }
#endif
    return 0;
}
