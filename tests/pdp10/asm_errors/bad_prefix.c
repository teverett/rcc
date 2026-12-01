// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown operand prefix 'x'
// rcc rejects this asm block: Only 'i' may precede a bracketed operand.
int main() {
#if defined(__PDP10__)
    asm {
        move 1,x[3+4]
    }
#endif
    return 0;
}
