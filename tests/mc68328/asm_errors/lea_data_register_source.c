// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lea' can't use a data register ('d2') as its source
// rcc rejects this asm block: LEA needs a control addressing mode.
int main() {
#ifdef __MC68328__
    asm {
        nop
        lea d2,a0
    }
#endif
    return 0;
}
