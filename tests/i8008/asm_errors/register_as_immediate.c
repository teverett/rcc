// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mvi': 'b' is a register; this operand must be an 8-bit value
// rcc rejects this asm block: mvi needs an 8-bit value, not a register.
int main() {
#if defined(__8008__)
    asm {
        hlt
        mvi a, b
        hlt
    }
#endif
    return 0;
}
