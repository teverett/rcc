// STM8 SRL: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0x44 0x34 0x10 0x72 0x54 0x12 0x34 0x74 0x64 0x10 0x72 0x44 0x12 0x34 0x90 0x74
// EXPECT_BYTES: 0x90 0x64 0x10 0x90 0x44 0x12 0x34 0x04 0x10 0x92 0x34 0x10 0x72 0x34 0x12 0x34
// EXPECT_BYTES: 0x92 0x64 0x10 0x72 0x64 0x12 0x34 0x91 0x64 0x10
int main() {
#if defined(__STM8__)
    asm {
            srl a
            srl $10
            srl $1234
            srl (x)
            srl ($10,x)
            srl ($1234,x)
            srl (y)
            srl ($10,y)
            srl ($1234,y)
            srl ($10,sp)
            srl [$10.w]
            srl [$1234.w]
            srl ([$10.w],x)
            srl ([$1234.w],x)
            srl ([$10.w],y)
    }
#endif
    return 0;
}
