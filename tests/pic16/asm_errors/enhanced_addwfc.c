// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addwfc' belongs to the enhanced mid-range/PIC18
// EXPECT_ERROR_TEXT: in 'addwfc 0x20, f'
// rcc rejects this asm block: ADDWFC is an enhanced mid-range (PIC16F1xxx)/PIC18 instruction.
int main() {
#if defined(__PIC16__)
    asm {
        addwfc 0x20, f
        nop
    }
#endif
    return 0;
}
