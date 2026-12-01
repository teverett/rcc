// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: takes 3 operands
// rcc rejects this asm block: an operate instruction with two operands.
int main() {
#if defined(__alpha__)
    asm {
        nop
        addq t0,t1
        nop
    }
#endif
    return 0;
}
