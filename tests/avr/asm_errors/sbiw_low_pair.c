// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sbiw': register must be r24, r26, r28 or r30, not 'r22'
// rcc rejects this asm block: sbiw only reaches r24-r31.
int main() {
#if defined(__AVR__)
    asm {
        nop
        sbiw r22, 1
        nop
    }
#endif
    return 0;
}
