// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'int'
// rcc rejects this asm block: an x86 instruction.
int main() {
#if defined(__Z80__)
    asm {
        nop
        int 0x21
        nop
    }
#endif
    return 0;
}
