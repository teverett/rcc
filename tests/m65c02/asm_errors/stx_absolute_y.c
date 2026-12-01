// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'stx' has no absolute,Y addressing mode
// rcc rejects this asm block: STX has zp,Y but no abs,Y.
int main() {
#if defined(__65C02__)
    asm {
        nop
        stx 0x1234, y
    }
#endif
    return 0;
}
