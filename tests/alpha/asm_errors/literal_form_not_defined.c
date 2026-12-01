// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be an integer register
// rcc rejects this asm block: a literal operand on sextb, which is defined with a register only.
int main() {
#if defined(__alpha__)
    asm {
        nop
        sextb 7,t2
        nop
    }
#endif
    return 0;
}
