// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: can't be a modify or write operand
// rcc rejects this asm block: the error is on the block's third line.
int main() {
#if defined(__VAX__)
    asm {
        movl #1,r0
        movl #2,r1
        clrl #0
    }
#endif
    return 0;
}
