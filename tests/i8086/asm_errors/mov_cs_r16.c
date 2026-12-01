// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'mov cs, ...' isn't a valid instruction
// TARGET: 8086
// rcc rejects this asm block (mov cs,r16).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov cs, ax
    }
#endif
    return 0;
}
