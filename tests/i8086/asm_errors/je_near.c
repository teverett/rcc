// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: near conditional jump is an 80386 instruction
// TARGET: 8086
// rcc rejects this asm block (je near).
int main() {
#if defined(__8086__)
    asm {
        nop
        je near L668
        L668:
    }
#endif
    return 0;
}
