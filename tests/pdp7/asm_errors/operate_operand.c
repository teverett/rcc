// An operate mnemonic takes no operand.
// EXPECT_ERROR: unexpected operand '5' for 'cla'
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        cla 5
    }
#endif
    return 0;
}
