// The rcc dialect's ldind/stind family the code generator emits.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x8D480000 0x8FA9FFFC 0x81480000 0x83A9FFFC 0x91480000 0x93A9FFFC
// EXPECT_WORDS: 0x85480000 0x87A9FFFC 0x95480000 0x97A9FFFC 0xAD480000 0xAFA9FFFC
// EXPECT_WORDS: 0xA1480000 0xA3A9FFFC 0xA5480000 0xA7A9FFFC
int main() {
#if defined(__R10000__)
    asm {
        ldind t2,t0
        ldind sp,t1,-4
        ldindb t2,t0
        ldindb sp,t1,-4
        ldindbu t2,t0
        ldindbu sp,t1,-4
        ldindh t2,t0
        ldindh sp,t1,-4
        ldindhu t2,t0
        ldindhu sp,t1,-4
        stind t2,t0
        stind sp,t1,-4
        stindb t2,t0
        stindb sp,t1,-4
        stindh t2,t0
        stindh sp,t1,-4
    }
#endif
    return 0;
}
