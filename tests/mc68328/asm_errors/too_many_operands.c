// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'neg' takes one operand, got 2
// rcc rejects this asm block: NEG has a single operand.
int main() {
#ifdef __MC68328__
    asm {
        neg.w d0,d1
    }
#endif
    return 0;
}
