// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmp': 'h' is a register; this operand must be an address
// rcc rejects this asm block: JMP has no register form (that's PCHL).
int main() {
#if defined(__8080__)
    asm {
        nop
        jmp h
        nop
    }
#endif
    return 0;
}
