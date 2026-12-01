// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ret' needs 0 operands, got 1
// rcc rejects this asm block: RET takes no operands.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ret a
        nop
    }
#endif
    return 0;
}
