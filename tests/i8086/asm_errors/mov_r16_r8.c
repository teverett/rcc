// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: operand sizes don't match
// TARGET: 8086
// rcc rejects this asm block (mov r16,r8).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, bl
    }
#endif
    return 0;
}
