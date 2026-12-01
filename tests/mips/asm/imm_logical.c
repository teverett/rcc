// Zero-extended immediate logical instructions and lui (andi/ori/xori/lui).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x31280000 0x3128FFFF 0x33F01234 0x35280000 0x3528FFFF 0x37F01234
// EXPECT_WORDS: 0x39280000 0x3928FFFF 0x3BF01234 0x3C080000 0x3C08FFFF 0x3C1D8010
int main() {
#if defined(__R10000__)
    asm {
        andi t0,t1,0
        andi t0,t1,65535
        andi s0,ra,0x1234
        ori t0,t1,0
        ori t0,t1,65535
        ori s0,ra,0x1234
        xori t0,t1,0
        xori t0,t1,65535
        xori s0,ra,0x1234
        lui t0,0
        lui t0,65535
        lui sp,0x8010
    }
#endif
    return 0;
}
