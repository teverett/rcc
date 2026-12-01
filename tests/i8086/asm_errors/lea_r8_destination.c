// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: destination must be a 16-bit register
// TARGET: 8086
// rcc rejects this asm block (lea r8 destination).
int main() {
#if defined(__8086__)
    asm {
        nop
        lea al, [bx]
    }
#endif
    return 0;
}
