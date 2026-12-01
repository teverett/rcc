// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes no operand
// rcc rejects this asm block: RSB has no operand.
int main() {
#if defined(__VAX__)
    asm {
        rsb r1
    }
#endif
    return 0;
}
