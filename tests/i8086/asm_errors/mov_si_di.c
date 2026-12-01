// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: at most one index register
// TARGET: 8086
// rcc rejects this asm block (mov [si+di]).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, [si+di]
    }
#endif
    return 0;
}
