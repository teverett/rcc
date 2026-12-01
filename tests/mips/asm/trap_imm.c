// MIPS II immediate trap-on-condition instructions.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x05080005 0x05088000 0x07E87FFF 0x05090005 0x05098000 0x07E97FFF
// EXPECT_WORDS: 0x050A0005 0x050A8000 0x07EA7FFF 0x050B0005 0x050B8000 0x07EB7FFF
// EXPECT_WORDS: 0x050C0005 0x050C8000 0x07EC7FFF 0x050E0005 0x050E8000 0x07EE7FFF
int main() {
#if defined(__R10000__)
    asm {
        tgei t0,5
        tgei t0,-32768
        tgei ra,32767
        tgeiu t0,5
        tgeiu t0,-32768
        tgeiu ra,32767
        tlti t0,5
        tlti t0,-32768
        tlti ra,32767
        tltiu t0,5
        tltiu t0,-32768
        tltiu ra,32767
        teqi t0,5
        teqi t0,-32768
        teqi ra,32767
        tnei t0,5
        tnei t0,-32768
        tnei ra,32767
    }
#endif
    return 0;
}
