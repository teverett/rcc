// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'cjne' takes 3 operands, got 2
// EXPECT_ERROR_TEXT: in 'cjne a, #1'
// rcc rejects this asm block: CJNE needs a branch target.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        cjne a, #1
        nop
    }
#endif
    return 0;
}
