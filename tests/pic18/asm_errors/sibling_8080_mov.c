// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unsupported instruction 'mov'
// EXPECT_ERROR_TEXT: in 'mov 0x20, 0x21'
// rcc rejects this asm block: MOV is an 8080/x86 instruction.
int main() {
#if defined(__PIC18__)
    asm {
        mov 0x20, 0x21
        nop
    }
#endif
    return 0;
}
