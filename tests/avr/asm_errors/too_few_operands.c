// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' takes 'rd, rr'
// rcc rejects this asm block: add needs two registers.
int main() {
#if defined(__AVR__)
    asm {
        nop
        add r0
        nop
    }
#endif
    return 0;
}
