// Jumps (j/jal to an address, jr, jalr).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x08000040 0x00000000 0x0BFFFFFF 0x00000000 0x0C000040 0x00000000
// EXPECT_WORDS: 0x0FFFFFFF 0x00000000 0x03E00008 0x00000000 0x03200008 0x00000000
// EXPECT_WORDS: 0x0320F809 0x00000000 0x0140F809 0x00000000 0x01208009 0x00000000
int main() {
#if defined(__R10000__)
    asm {
        j 0x80000100
        nop
        j 0x8FFFFFFC
        nop
        jal 0x80000100
        nop
        jal 0x8FFFFFFC
        nop
        jr ra
        nop
        jr t9
        nop
        jalr t9
        nop
        jalr ra,t2
        nop
        jalr s0,t1
        nop
    }
#endif
    return 0;
}
