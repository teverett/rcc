// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'rmb5' operand 300 isn't a zero-page address (0-255)
// rcc rejects this asm block: RMBn/SMBn address zero page only.
int main() {
#if defined(__65C02__)
    asm {
        rmb5 300
    }
#endif
    return 0;
}
