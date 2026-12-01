// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movlb': bank 16 must be 0-15
// EXPECT_ERROR_TEXT: in 'movlb 16'
// rcc rejects this asm block: the PIC18F2420's BSR selects banks 0-15.
int main() {
#if defined(__PIC18__)
    asm {
        movlb 16
        nop
    }
#endif
    return 0;
}
