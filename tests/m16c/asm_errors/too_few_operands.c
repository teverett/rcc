// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add.w' needs 2 operands, not 1
// rcc rejects this asm block: operand count.
int main() {
#if defined(__M16C__)
    asm {
        nop
        add.w r0
        nop
    }
#endif
    return 0;
}
