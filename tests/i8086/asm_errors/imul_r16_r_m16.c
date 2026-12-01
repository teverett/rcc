// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 80386 instruction
// TARGET: i286
// rcc rejects this asm block (imul r16,r/m16).
int main() {
#if defined(__8086__)
    asm {
        nop
        imul ax, bx
    }
#endif
    return 0;
}
