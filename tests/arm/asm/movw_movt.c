// ARM movw/movt 16-bit immediates.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE3001000 0xE3401000 0xE3011234 0xE3411234 0xE30F1FFF 0xE34F1FFF
// EXPECT_WORDS: 0xE30AEBCD
int main() {
#if defined(__ARMV7A__)
    asm {
        movw r1, 0
        movt r1, 0
        movw r1, 0x1234
        movt r1, 0x1234
        movw r1, 0xffff
        movt r1, 0xffff
        movw lr, 0xabcd
    }
#endif
    return 0;
}
