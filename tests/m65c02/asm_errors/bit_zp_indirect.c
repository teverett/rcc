// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'bit' has no (zero-page) addressing mode
// rcc rejects this asm block: BIT gained #imm, zp,X and abs,X on the 65C02, but not (zp).
int main() {
#if defined(__65C02__)
    asm {
        bit (0x12)
        nop
    }
#endif
    return 0;
}
