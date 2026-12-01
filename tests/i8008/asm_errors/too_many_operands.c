// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' takes 0 or 1 operand(s), not 2
// rcc rejects this asm block: add takes no operand (MCS-8) or one register (8080 style).
int main() {
#if defined(__8008__)
    asm {
        hlt
        add a, b
        hlt
    }
#endif
    return 0;
}
