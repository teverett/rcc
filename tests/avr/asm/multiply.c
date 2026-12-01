// AVR hardware multiply: mul (any register), muls (r16-r31), mulsu/fmul/fmuls/fmulsu (r16-r23).
// Assembled through an asm block; the linked image must contain these words in order
// (expected values from tests/isa/avr.txt).
// EXPECT_WORDS: 0x9E0F 0x9DF0 0x020F 0x02F0 0x0307 0x0370 0x030F 0x0378 0x0387 0x03F0 0x038F 0x03F8
int main() {
#if defined(__AVR__)
    asm {
        mul r0, r31
        mul r31, r0
        muls r16, r31
        muls r31, r16
        mulsu r16, r23
        mulsu r23, r16
        fmul r16, r23
        fmul r23, r16
        fmuls r16, r23
        fmuls r23, r16
        fmulsu r16, r23
        fmulsu r23, r16
    }
#endif
    return 0;
}
