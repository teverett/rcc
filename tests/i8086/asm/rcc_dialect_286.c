// Rcc dialect.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// TARGET: i286
// EXPECT_BYTES: 0x6A 0x7F
int main() {
#if defined(__80286__)
    asm {
        pushb 0x7f
    }
#endif
    return 0;
}
