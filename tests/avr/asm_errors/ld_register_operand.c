// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' needs an X/Y/Z pointer operand
// rcc rejects this asm block: ld reads through a pointer, not a register.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ld r0, r1
        nop
    }
#endif
    return 0;
}
