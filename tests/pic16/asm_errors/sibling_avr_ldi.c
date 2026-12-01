// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'ldi'
// EXPECT_ERROR_TEXT: in 'ldi 16, 1'
// rcc rejects this asm block: LDI is an AVR instruction, not a PIC16 one.
int main() {
#if defined(__PIC16__)
    asm {
        ldi 16, 1
        nop
    }
#endif
    return 0;
}
