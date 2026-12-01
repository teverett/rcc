// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'mov'
// EXPECT_ERROR_TEXT: in 'mov a, b'
// rcc rejects this asm block: MOV is an 8080/8051 instruction, not a PIC16 one.
int main() {
#if defined(__PIC16__)
    asm {
        mov a, b
        nop
    }
#endif
    return 0;
}
