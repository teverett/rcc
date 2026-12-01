// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'ld'
// EXPECT_ERROR_TEXT: in 'ld 0x20'
// rcc rejects this asm block: LD is a Z80 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        ld 0x20
        nop
    }
#endif
    return 0;
}
