// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: trap vector 20 out of range 0..15
// rcc rejects this asm block: TRAP has sixteen vectors.
int main() {
#ifdef __MC68328__
    asm {
        trap #20
    }
#endif
    return 0;
}
