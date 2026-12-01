// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov' takes 2 operand(s), not 1
// rcc rejects this asm block: MOV needs a source.
int main() {
#if defined(__8080__)
    asm {
        nop
        mov a
        nop
    }
#endif
    return 0;
}
