// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'xthl' takes 0 operand(s), not 1
// rcc rejects this asm block: XTHL has no operand.
int main() {
#if defined(__8080__)
    asm {
        nop
        xthl h
        nop
    }
#endif
    return 0;
}
