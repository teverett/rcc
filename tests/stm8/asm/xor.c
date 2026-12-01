// STM8 XOR: every addressing mode in tests/isa/stm8.txt, assembled through an asm block;
// the linked image must contain these bytes in order (PM0044 opcode tables).
// EXPECT_BYTES: 0xA8 0x55 0xB8 0x10 0xC8 0x12 0x34 0xF8 0xE8 0x10 0xD8 0x12 0x34 0x90 0xF8 0x90
// EXPECT_BYTES: 0xE8 0x10 0x90 0xD8 0x12 0x34 0x18 0x10 0x92 0xC8 0x10 0x72 0xC8 0x12 0x34 0x92
// EXPECT_BYTES: 0xD8 0x10 0x72 0xD8 0x12 0x34 0x91 0xD8 0x10
int main() {
#if defined(__STM8__)
    asm {
            xor a,#$55
            xor a,$10
            xor a,$1234
            xor a,(x)
            xor a,($10,x)
            xor a,($1234,x)
            xor a,(y)
            xor a,($10,y)
            xor a,($1234,y)
            xor a,($10,sp)
            xor a,[$10.w]
            xor a,[$1234.w]
            xor a,([$10.w],x)
            xor a,([$1234.w],x)
            xor a,([$10.w],y)
    }
#endif
    return 0;
}
