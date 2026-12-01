// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'r0' is a 16-bit register
// rcc rejects this asm block: a .b operand needs an 8-bit register.
int main() {
#if defined(__M16C__)
    asm {
        nop
        add.b r0,r1l
        nop
    }
#endif
    return 0;
}
