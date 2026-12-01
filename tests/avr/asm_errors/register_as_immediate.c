// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldi' takes 'rd, K'
// rcc rejects this asm block: ldi's second operand is an immediate.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ldi r16, r17
        nop
    }
#endif
    return 0;
}
