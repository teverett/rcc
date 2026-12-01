// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'decf' needs exactly 2 operand(s)
// EXPECT_ERROR_TEXT: in 'decf 0x20'
// rcc rejects this asm block: every byte-oriented f,d instruction needs its destination.
int main() {
#if defined(__PIC16__)
    asm {
        decf 0x20
        nop
    }
#endif
    return 0;
}
