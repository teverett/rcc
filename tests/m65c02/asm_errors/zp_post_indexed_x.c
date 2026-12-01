// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: '(zp), x' isn't a 65C02 addressing mode
// rcc rejects this asm block: (zp),X is not an addressing mode; (zp,X) is spelled (zp+x).
int main() {
#if defined(__65C02__)
    asm {
        lda (0x12), x
    }
#endif
    return 0;
}
