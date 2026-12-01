// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'cmp' takes 2 operands, got 1
// rcc rejects this asm block: CMP needs a source and a destination.
int main() {
#ifdef __MC68328__
    asm {
        cmp.l d1
    }
#endif
    return 0;
}
