// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'setf' belongs to the enhanced mid-range/PIC18
// EXPECT_ERROR_TEXT: in 'setf 0x20'
// rcc rejects this asm block: SETF is a PIC18 instruction.
int main() {
#if defined(__PIC16__)
    asm {
        setf 0x20
        nop
    }
#endif
    return 0;
}
