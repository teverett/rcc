// STM8 BCP: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xA5 0x55 0xB5 0x10 0xC5 0x12 0x34 0xF5 0xE5 0x10 0xD5 0x12 0x34 0x90 0xF5 0x90
// EXPECT_BYTES: 0xE5 0x10 0x90 0xD5 0x12 0x34 0x15 0x10 0x92 0xC5 0x10 0x72 0xC5 0x12 0x34 0x92
// EXPECT_BYTES: 0xD5 0x10 0x72 0xD5 0x12 0x34 0x91 0xD5 0x10
int main() {
#if defined(__STM8__)
    asm {
            bcp a,#$55
            bcp a,$10
            bcp a,$1234
            bcp a,(x)
            bcp a,($10,x)
            bcp a,($1234,x)
            bcp a,(y)
            bcp a,($10,y)
            bcp a,($1234,y)
            bcp a,($10,sp)
            bcp a,[$10.w]
            bcp a,[$1234.w]
            bcp a,([$10.w],x)
            bcp a,([$1234.w],x)
            bcp a,([$10.w],y)
    }
#endif
    return 0;
}
