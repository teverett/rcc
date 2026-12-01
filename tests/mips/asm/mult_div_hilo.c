// Multiply/divide and the HI/LO moves (mult/multu/div/divu/mfhi/mflo/mthi/mtlo).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x01090018 0x03F00018 0x01090019 0x03F00019 0x0109001A 0x03F0001A
// EXPECT_WORDS: 0x0109001B 0x03F0001B 0x00004010 0x0000F810 0x00004012 0x0000F812
// EXPECT_WORDS: 0x01000011 0x03E00011 0x01000013 0x03E00013
int main() {
#if defined(__R10000__)
    asm {
        mult t0,t1
        mult ra,s0
        multu t0,t1
        multu ra,s0
        div t0,t1
        div ra,s0
        divu t0,t1
        divu ra,s0
        mfhi t0
        mfhi ra
        mflo t0
        mflo ra
        mthi t0
        mthi ra
        mtlo t0
        mtlo ra
    }
#endif
    return 0;
}
