// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'jsr' has no (absolute,X) addressing mode
// rcc rejects this asm block: Only JMP has the 65C02 (abs,X) form; JSR is absolute only.
int main() {
#if defined(__65C02__)
    asm {
        nop
        nop
        jsr (0x1234+x)
    }
#endif
    return 0;
}
