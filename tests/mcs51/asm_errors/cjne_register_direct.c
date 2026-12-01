// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'cjne' compares @ri or rn only against an immediate
// EXPECT_ERROR_TEXT: in 'here: cjne r0, 0x30, here'
// rcc rejects this asm block: CJNE Rn only compares against an immediate.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        here: cjne r0, 0x30, here
        nop
    }
#endif
    return 0;
}
