// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'hw_mfpr'
// rcc rejects this asm block: an implementation-specific PALcode-only instruction.
int main() {
#if defined(__alpha__)
    asm {
        nop
        hw_mfpr t0,0
        nop
    }
#endif
    return 0;
}
