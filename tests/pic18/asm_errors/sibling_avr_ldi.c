// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'ldi'
// EXPECT_ERROR_TEXT: in 'ldi 16, 5'
// rcc rejects this asm block: LDI is an AVR instruction.
int main() {
#if defined(__PIC18__)
    asm {
        ldi 16, 5
        nop
    }
#endif
    return 0;
}
