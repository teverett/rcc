// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'djnz'
// EXPECT_ERROR_TEXT: in 'djnz 0x20, 0'
// rcc rejects this asm block: DJNZ is an 8051 instruction, not a PIC16 one.
int main() {
#if defined(__PIC16__)
    asm {
        djnz 0x20, 0
        nop
    }
#endif
    return 0;
}
