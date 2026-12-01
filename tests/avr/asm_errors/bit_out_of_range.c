// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'bst': bit number out of range 0..7
// rcc rejects this asm block: a register has bits 0-7.
int main() {
#if defined(__AVR__)
    asm {
        nop
        bst r0, 8
        nop
    }
#endif
    return 0;
}
