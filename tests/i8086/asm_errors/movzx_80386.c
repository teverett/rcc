// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 80386-or-later instruction
// TARGET: 8086
// rcc rejects this asm block (movzx 80386).
int main() {
#if defined(__8086__)
    asm {
        nop
        movzx ax, bl
    }
#endif
    return 0;
}
