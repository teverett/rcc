// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov' takes 2 operand(s), not 1
// rcc rejects this asm block: mov needs two registers.
int main() {
#if defined(__8008__)
    asm {
        hlt
        mov a
        hlt
    }
#endif
    return 0;
}
