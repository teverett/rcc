// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'push' needs a 16-bit register
// TARGET: 8086
// rcc rejects this asm block (push r8).
int main() {
#if defined(__8086__)
    asm {
        nop
        push al
    }
#endif
    return 0;
}
