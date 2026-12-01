// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lslf' belongs to the PIC16
// EXPECT_ERROR_TEXT: in 'lslf 0x25, f'
// rcc rejects this asm block: LSLF is an enhanced mid-range PIC16 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        lslf 0x25, f
        nop
    }
#endif
    return 0;
}
