// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'djnz'
// EXPECT_ERROR_TEXT: in 'djnz 0x20'
// rcc rejects this asm block: DJNZ is an 8051/Z80 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        djnz 0x20
        nop
    }
#endif
    return 0;
}
