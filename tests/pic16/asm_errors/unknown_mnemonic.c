// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'xyzzy'
// EXPECT_ERROR_TEXT: in 'xyzzy 1'
// rcc rejects this asm block: rcc rejects this asm block: there's no such PIC16 instruction.
int main() {
#if defined(__PIC16__)
    asm {
        xyzzy 1
        nop
    }
#endif
    return 0;
}
