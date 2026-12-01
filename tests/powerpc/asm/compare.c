// cmp/cmpl/cmpi/cmpli and the cmpw/cmplw/cmpwi/cmplwi simplified forms.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x7C032000 0x7F9F0000 0x7C032040 0x7F9F0040 0x2C03FFFF 0x2F9F7FFF 0x2803FFFF 0x2A9F0000
// EXPECT_WORDS: 0x7C032000 0x7F1F0000 0x7C032040 0x7F1F0040 0x2C038000 0x2C847FFF 0x2803FFFF 0x29040000
int main() {
#if defined(__POWERPC__)
    asm {
        cmp cr0,0,r3,r4
        cmp cr7,0,r31,r0
        cmpl cr0,0,r3,r4
        cmpl cr7,0,r31,r0
        cmpi cr0,0,r3,-1
        cmpi cr7,0,r31,32767
        cmpli cr0,0,r3,65535
        cmpli cr5,0,r31,0
        cmpw r3,r4
        cmpw cr6,r31,r0
        cmplw r3,r4
        cmplw cr6,r31,r0
        cmpwi r3,-32768
        cmpwi cr1,r4,32767
        cmplwi r3,65535
        cmplwi cr2,r4,0
    }
#endif
    return 0;
}
