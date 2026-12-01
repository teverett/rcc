// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldi': register must be r16-r31, not 'r15'
// rcc rejects this asm block: ldi only reaches r16-r31.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ldi r15, 0
        nop
    }
#endif
    return 0;
}
