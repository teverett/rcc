// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'incw' needs 1 operand, got 2
// rcc rejects this asm block: INCW takes one register.
int main() {
#if defined(__STM8__)
    asm {
        nop
        incw x,y
        nop
    }
#endif
    return 0;
}
