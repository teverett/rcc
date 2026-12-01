// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'pop cs' isn't a valid instruction
// TARGET: 8086
// rcc rejects this asm block (pop cs).
int main() {
#if defined(__8086__)
    asm {
        nop
        pop cs
    }
#endif
    return 0;
}
