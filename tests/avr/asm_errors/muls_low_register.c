// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'muls': registers must be r16-r31, not 'r15'
// rcc rejects this asm block: muls only reaches r16-r31.
int main() {
#if defined(__AVR__)
    asm {
        nop
        muls r15, r16
        nop
    }
#endif
    return 0;
}
