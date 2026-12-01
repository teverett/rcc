// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unknown instruction 'bl'
// EXPECT_ERROR_TEXT: in 'bl 0x1000'
// rcc rejects this asm block: an ARM instruction.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        bl 0x1000
    }
#endif
    return 0;
}
