// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: use 'jmpr'/'gosbvlr' to go through a register
// EXPECT_ERROR_TEXT: in 'goto a'
// rcc rejects this asm block: goto takes an address; jmpr jumps through a register.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        goto a
    }
#endif
    return 0;
}
