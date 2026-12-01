// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'ax' can't address memory
// TARGET: 8086
// rcc rejects this asm block (mov [ax]).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, [ax]
    }
#endif
    return 0;
}
