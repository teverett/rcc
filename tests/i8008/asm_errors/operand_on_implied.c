// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rlc' takes 0 operand(s), not 1
// rcc rejects this asm block: rlc takes no operand.
int main() {
#if defined(__8008__)
    asm {
        hlt
        rlc a
        hlt
    }
#endif
    return 0;
}
