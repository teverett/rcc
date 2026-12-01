// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: is a prefix
// TARGET: 8086
// rcc rejects this asm block (lock operand on the same line).
int main() {
#if defined(__8086__)
    asm {
        nop
        lock nop
    }
#endif
    return 0;
}
