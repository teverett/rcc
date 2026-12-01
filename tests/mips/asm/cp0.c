// R4000 CP0 instructions (mfc0/mtc0/tlbr/tlbwi/tlbwr/tlbp/eret/cache).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x40086000 0x401A7000 0x40886000 0x40804800 0x42000001 0x42000002
// EXPECT_WORDS: 0x42000006 0x42000008 0x42000018 0xBD210008 0xBFBFFFFC
int main() {
#if defined(__R10000__)
    asm {
        mfc0 t0,$12
        mfc0 k0,$14
        mtc0 t0,$12
        mtc0 zero,$9
        tlbr
        tlbwi
        tlbwr
        tlbp
        eret
        cache 1,8(t1)
        cache 31,-4(sp)
    }
#endif
    return 0;
}
