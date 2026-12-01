// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't be bracketed
// rcc rejects this asm block: The AC field is a register number, not a memory operand.
int main() {
#if defined(__PDP10__)
    asm {
        move [1],0100
    }
#endif
    return 0;
}
