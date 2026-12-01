// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ret' takes no operands
// rcc rejects this asm block: ret has no operand.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ret 1
        nop
    }
#endif
    return 0;
}
