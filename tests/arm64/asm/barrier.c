// AArch64 clrex/dsb/dmb/isb.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD5033F5F 0xD503355F 0xD503319F 0xD503329F 0xD503339F 0xD503359F
// EXPECT_WORDS: 0xD503369F 0xD503379F 0xD503399F 0xD5033A9F 0xD5033B9F 0xD5033D9F
// EXPECT_WORDS: 0xD5033E9F 0xD5033F9F 0xD5033C9F 0xD503389F 0xD50331BF 0xD50332BF
// EXPECT_WORDS: 0xD50333BF 0xD50335BF 0xD50336BF 0xD50337BF 0xD50339BF 0xD5033ABF
// EXPECT_WORDS: 0xD5033BBF 0xD5033DBF 0xD5033EBF 0xD5033FBF 0xD5033CBF 0xD50338BF
// EXPECT_WORDS: 0xD5033FDF 0xD5033FDF 0xD50335DF
int main() {
#if defined(__aarch64__)
    asm {
        clrex
        clrex 5
        dsb oshld
        dsb oshst
        dsb osh
        dsb nshld
        dsb nshst
        dsb nsh
        dsb ishld
        dsb ishst
        dsb ish
        dsb ld
        dsb st
        dsb sy
        dsb 12
        dsb 8
        dmb oshld
        dmb oshst
        dmb osh
        dmb nshld
        dmb nshst
        dmb nsh
        dmb ishld
        dmb ishst
        dmb ish
        dmb ld
        dmb st
        dmb sy
        dmb 12
        dmb 8
        isb
        isb sy
        isb 5
    }
#endif
    return 0;
}
