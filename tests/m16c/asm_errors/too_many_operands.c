// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov.w' needs 2 operands, not 3
// rcc rejects this asm block: operand count.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w r0,r1,r2
        nop
    }
#endif
    return 0;
}
