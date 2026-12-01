// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'r0l' is an 8-bit register
// rcc rejects this asm block: a .w operand needs a 16-bit register.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w r0l,r1
        nop
    }
#endif
    return 0;
}
