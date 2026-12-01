// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unexpected operand '5' for 'cla'
// rcc rejects this asm block: cla takes no operand.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        cla 5
        hlt
    }
#endif
    return 0;
}
