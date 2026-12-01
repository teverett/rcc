// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mvi': 'b' is a register; this operand must be an 8-bit value
// rcc rejects this asm block: MVI's second operand is data.
int main() {
#if defined(__8080__)
    asm {
        nop
        mvi a, b
        nop
    }
#endif
    return 0;
}
