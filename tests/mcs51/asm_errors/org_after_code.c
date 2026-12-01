// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'org' must come before any code
// EXPECT_ERROR_TEXT: in 'org 0x100'
// rcc rejects this asm block: org can only start a program.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        org 0x100
        nop
    }
#endif
    return 0;
}
