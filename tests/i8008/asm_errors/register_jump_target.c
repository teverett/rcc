// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmp': 'h' is a register; this operand must be an address
// rcc rejects this asm block: the 8008 has no register-indirect jump.
int main() {
#if defined(__8008__)
    asm {
        hlt
        jmp h
        hlt
    }
#endif
    return 0;
}
