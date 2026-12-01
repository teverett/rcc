// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be an integer register
// rcc rejects this asm block: a floating-point register in an integer instruction.
int main() {
#if defined(__alpha__)
    asm {
        nop
        addq f1,t1,t2
        nop
    }
#endif
    return 0;
}
