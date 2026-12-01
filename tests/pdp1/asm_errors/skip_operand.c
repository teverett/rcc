// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unexpected operand '0100' for 'sza'
// rcc rejects this asm block: sza takes no operand.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        sza 0100
        hlt
    }
#endif
    return 0;
}
