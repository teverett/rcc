// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'ret' takes 0 operands, got 1
// EXPECT_ERROR_TEXT: in 'ret 1'
// rcc rejects this asm block: RET takes no operand.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        ret 1
        nop
    }
#endif
    return 0;
}
