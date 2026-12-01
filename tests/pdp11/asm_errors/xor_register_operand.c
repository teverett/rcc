// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs a general register here
// rcc rejects this asm block: XOR's first operand is a register field.
int main() {
#if defined(__PDP11__)
    asm {
        xor #1,r2
    }
#endif
    return 0;
}
