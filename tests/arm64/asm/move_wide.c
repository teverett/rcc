// AArch64 movz/movn/movk.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD2800007 0xD2A00007 0xD2C00007 0xD2E00007 0x52800007 0x52A00007
// EXPECT_WORDS: 0xD2800027 0xD2A00027 0xD2C00027 0xD2E00027 0x52800027 0x52A00027
// EXPECT_WORDS: 0xD29FFFE7 0xD2BFFFE7 0xD2DFFFE7 0xD2FFFFE7 0x529FFFE7 0x52BFFFE7
// EXPECT_WORDS: 0xD2824687 0xD2A24687 0xD2C24687 0xD2E24687 0x52824687 0x52A24687
// EXPECT_WORDS: 0xD28000BE 0xD28000BF 0x92800007 0x92A00007 0x92C00007 0x92E00007
// EXPECT_WORDS: 0x12800007 0x12A00007 0x92800027 0x92A00027 0x92C00027 0x92E00027
// EXPECT_WORDS: 0x12800027 0x12A00027 0x929FFFE7 0x92BFFFE7 0x92DFFFE7 0x92FFFFE7
// EXPECT_WORDS: 0x129FFFE7 0x12BFFFE7 0x92824687 0x92A24687 0x92C24687 0x92E24687
// EXPECT_WORDS: 0x12824687 0x12A24687 0x928000BE 0x928000BF 0xF2800007 0xF2A00007
// EXPECT_WORDS: 0xF2C00007 0xF2E00007 0x72800007 0x72A00007 0xF2800027 0xF2A00027
// EXPECT_WORDS: 0xF2C00027 0xF2E00027 0x72800027 0x72A00027 0xF29FFFE7 0xF2BFFFE7
// EXPECT_WORDS: 0xF2DFFFE7 0xF2FFFFE7 0x729FFFE7 0x72BFFFE7 0xF2824687 0xF2A24687
// EXPECT_WORDS: 0xF2C24687 0xF2E24687 0x72824687 0x72A24687 0xF28000BE 0xF28000BF
int main() {
#if defined(__aarch64__)
    asm {
        movz x7, 0
        movz x7, 0, lsl 16
        movz x7, 0, lsl 32
        movz x7, 0, lsl 48
        movz w7, 0
        movz w7, 0, lsl 16
        movz x7, 1
        movz x7, 1, lsl 16
        movz x7, 1, lsl 32
        movz x7, 1, lsl 48
        movz w7, 1
        movz w7, 1, lsl 16
        movz x7, 0xffff
        movz x7, 0xffff, lsl 16
        movz x7, 0xffff, lsl 32
        movz x7, 0xffff, lsl 48
        movz w7, 0xffff
        movz w7, 0xffff, lsl 16
        movz x7, 0x1234
        movz x7, 0x1234, lsl 16
        movz x7, 0x1234, lsl 32
        movz x7, 0x1234, lsl 48
        movz w7, 0x1234
        movz w7, 0x1234, lsl 16
        movz x30, 5, lsl 0
        movz xzr, 5
        movn x7, 0
        movn x7, 0, lsl 16
        movn x7, 0, lsl 32
        movn x7, 0, lsl 48
        movn w7, 0
        movn w7, 0, lsl 16
        movn x7, 1
        movn x7, 1, lsl 16
        movn x7, 1, lsl 32
        movn x7, 1, lsl 48
        movn w7, 1
        movn w7, 1, lsl 16
        movn x7, 0xffff
        movn x7, 0xffff, lsl 16
        movn x7, 0xffff, lsl 32
        movn x7, 0xffff, lsl 48
        movn w7, 0xffff
        movn w7, 0xffff, lsl 16
        movn x7, 0x1234
        movn x7, 0x1234, lsl 16
        movn x7, 0x1234, lsl 32
        movn x7, 0x1234, lsl 48
        movn w7, 0x1234
        movn w7, 0x1234, lsl 16
        movn x30, 5, lsl 0
        movn xzr, 5
        movk x7, 0
        movk x7, 0, lsl 16
        movk x7, 0, lsl 32
        movk x7, 0, lsl 48
        movk w7, 0
        movk w7, 0, lsl 16
        movk x7, 1
        movk x7, 1, lsl 16
        movk x7, 1, lsl 32
        movk x7, 1, lsl 48
        movk w7, 1
        movk w7, 1, lsl 16
        movk x7, 0xffff
        movk x7, 0xffff, lsl 16
        movk x7, 0xffff, lsl 32
        movk x7, 0xffff, lsl 48
        movk w7, 0xffff
        movk w7, 0xffff, lsl 16
        movk x7, 0x1234
        movk x7, 0x1234, lsl 16
        movk x7, 0x1234, lsl 32
        movk x7, 0x1234, lsl 48
        movk w7, 0x1234
        movk w7, 0x1234, lsl 16
        movk x30, 5, lsl 0
        movk xzr, 5
    }
#endif
    return 0;
}
