// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: at most one base register
// TARGET: 8086
// rcc rejects this asm block (mov [bx+bp]).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, [bx+bp]
    }
#endif
    return 0;
}
