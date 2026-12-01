// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inc' takes 'rd'
// rcc rejects this asm block: inc takes one register.
int main() {
#if defined(__AVR__)
    asm {
        nop
        inc r0, r1
        nop
    }
#endif
    return 0;
}
