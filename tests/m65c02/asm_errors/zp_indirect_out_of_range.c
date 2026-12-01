// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'sta' operand 256 isn't a zero-page address (0-255)
// rcc rejects this asm block: The (zp) pointer must itself be in zero page.
int main() {
#if defined(__65C02__)
    asm {
        sta (0x100)
    }
#endif
    return 0;
}
