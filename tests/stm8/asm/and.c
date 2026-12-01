// STM8 AND: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xA4 0x55 0xB4 0x10 0xC4 0x12 0x34 0xF4 0xE4 0x10 0xD4 0x12 0x34 0x90 0xF4 0x90
// EXPECT_BYTES: 0xE4 0x10 0x90 0xD4 0x12 0x34 0x14 0x10 0x92 0xC4 0x10 0x72 0xC4 0x12 0x34 0x92
// EXPECT_BYTES: 0xD4 0x10 0x72 0xD4 0x12 0x34 0x91 0xD4 0x10
int main() {
#if defined(__STM8__)
    asm {
            and a,#$55
            and a,$10
            and a,$1234
            and a,(x)
            and a,($10,x)
            and a,($1234,x)
            and a,(y)
            and a,($10,y)
            and a,($1234,y)
            and a,($10,sp)
            and a,[$10.w]
            and a,[$1234.w]
            and a,([$10.w],x)
            and a,([$1234.w],x)
            and a,([$10.w],y)
    }
#endif
    return 0;
}
