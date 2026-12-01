// ARMv7-M LDRT/STRT family encodings.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/armm.txt).
// EXPECT_HALFWORDS: 0xF851 0x0E00 0xF851 0x0EFF 0xF859 0x8E04 0xF811 0x0E00 0xF811 0x0EFF
// EXPECT_HALFWORDS: 0xF819 0x8E04 0xF831 0x0E00 0xF831 0x0EFF 0xF839 0x8E04 0xF911 0x0E00
// EXPECT_HALFWORDS: 0xF911 0x0EFF 0xF919 0x8E04 0xF931 0x0E00 0xF931 0x0EFF 0xF939 0x8E04
// EXPECT_HALFWORDS: 0xF841 0x0E00 0xF841 0x0EFF 0xF849 0x8E04 0xF801 0x0E00 0xF801 0x0EFF
// EXPECT_HALFWORDS: 0xF809 0x8E04 0xF821 0x0E00 0xF821 0x0EFF 0xF829 0x8E04
int main() {
#if defined(__CORTEX_M3__)
    asm {
        ldrt r0, [r1]
        ldrt r0, [r1+255]
        ldrt r8, [r9+4]
        ldrbt r0, [r1]
        ldrbt r0, [r1+255]
        ldrbt r8, [r9+4]
        ldrht r0, [r1]
        ldrht r0, [r1+255]
        ldrht r8, [r9+4]
        ldrsbt r0, [r1]
        ldrsbt r0, [r1+255]
        ldrsbt r8, [r9+4]
        ldrsht r0, [r1]
        ldrsht r0, [r1+255]
        ldrsht r8, [r9+4]
        strt r0, [r1]
        strt r0, [r1+255]
        strt r8, [r9+4]
        strbt r0, [r1]
        strbt r0, [r1+255]
        strbt r8, [r9+4]
        strht r0, [r1]
        strht r0, [r1+255]
        strht r8, [r9+4]
    }
#endif
    return 0;
}
