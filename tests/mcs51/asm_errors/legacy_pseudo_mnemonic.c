// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unknown instruction 'mova'
// EXPECT_ERROR_TEXT: in 'mova 0x30'
// rcc rejects this asm block: only real Intel mnemonics are accepted, not invented shorthand.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mova 0x30
        nop
    }
#endif
    return 0;
}
