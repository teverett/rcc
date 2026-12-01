// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'jmpr' needs a register operand
// EXPECT_ERROR_TEXT: in 'jmpr 0x1000'
// rcc rejects this asm block: jmpr jumps through a register; goto takes an address.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        jmpr 0x1000
    }
#endif
    return 0;
}
