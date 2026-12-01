// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov' isn't a Z80 instruction - it's an Intel 8080 mnemonic
// rcc rejects this asm block: the 8080's MOV (the Z80 spells it LD).
int main() {
#if defined(__Z80__)
    asm {
        nop
        mov a, b
        nop
    }
#endif
    return 0;
}
