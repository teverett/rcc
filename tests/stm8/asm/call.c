// STM8 CALL: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xCD 0x12 0x34 0xFD 0xED 0x10 0xDD 0x12 0x34 0x90 0xFD 0x90 0xED 0x10 0x90 0xDD
// EXPECT_BYTES: 0x12 0x34 0x92 0xCD 0x10 0x72 0xCD 0x12 0x34 0x92 0xDD 0x10 0x72 0xDD 0x12 0x34
// EXPECT_BYTES: 0x91 0xDD 0x10
int main() {
#if defined(__STM8__)
    asm {
            call $1234
            call (x)
            call ($10,x)
            call ($1234,x)
            call (y)
            call ($10,y)
            call ($1234,y)
            call [$10.w]
            call [$1234.w]
            call ([$10.w],x)
            call ([$1234.w],x)
            call ([$10.w],y)
    }
#endif
    return 0;
}
