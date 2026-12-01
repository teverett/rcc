// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'foo'
// EXPECT_ERROR_TEXT: in 'foo 1'
// rcc rejects this asm block: rcc rejects this asm block: FOO is not a PIC18 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        foo 1
        nop
    }
#endif
    return 0;
}
