// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: a register can't be subtracted
// TARGET: 8086
// rcc rejects this asm block (mov [-bx]).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov ax, [4-bx]
    }
#endif
    return 0;
}
