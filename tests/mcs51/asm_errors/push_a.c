// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'push a' doesn't exist; use 'push acc'
// EXPECT_ERROR_TEXT: in 'push a'
// rcc rejects this asm block: PUSH takes a direct address; the accumulator is ACC (0xE0).
int main() {
#if defined(__MCS51__)
    asm {
        nop
        push a
        nop
    }
#endif
    return 0;
}
