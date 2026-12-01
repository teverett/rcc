// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'fmul': registers must be r16-r23, not 'r24'
// rcc rejects this asm block: fmul only reaches r16-r23.
int main() {
#if defined(__AVR__)
    asm {
        nop
        fmul r16, r24
        nop
    }
#endif
    return 0;
}
