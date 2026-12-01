// STM8 SUB: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xA0 0x55 0xB0 0x10 0xC0 0x12 0x34 0xF0 0xE0 0x10 0xD0 0x12 0x34 0x90 0xF0 0x90
// EXPECT_BYTES: 0xE0 0x10 0x90 0xD0 0x12 0x34 0x10 0x10 0x92 0xC0 0x10 0x72 0xC0 0x12 0x34 0x92
// EXPECT_BYTES: 0xD0 0x10 0x72 0xD0 0x12 0x34 0x91 0xD0 0x10 0x52 0x55
int main() {
#if defined(__STM8__)
    asm {
            sub a,#$55
            sub a,$10
            sub a,$1234
            sub a,(x)
            sub a,($10,x)
            sub a,($1234,x)
            sub a,(y)
            sub a,($10,y)
            sub a,($1234,y)
            sub a,($10,sp)
            sub a,[$10.w]
            sub a,[$1234.w]
            sub a,([$10.w],x)
            sub a,([$1234.w],x)
            sub a,([$10.w],y)
            sub sp,#$55
    }
#endif
    return 0;
}
