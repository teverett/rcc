// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmp' isn't a Z80 instruction - it's an Intel 8080 mnemonic
// rcc rejects this asm block: the 8080's JMP.
int main() {
#if defined(__Z80__)
    asm {
        nop
        jmp 0
        nop
    }
#endif
    return 0;
}
