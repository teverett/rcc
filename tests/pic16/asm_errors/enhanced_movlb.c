// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movlb' belongs to the enhanced mid-range/PIC18
// EXPECT_ERROR_TEXT: in 'movlb 1'
// rcc rejects this asm block: MOVLB is an enhanced mid-range/PIC18 instruction; this core banks via STATUS<RP1:RP0>.
int main() {
#if defined(__PIC16__)
    asm {
        movlb 1
        nop
    }
#endif
    return 0;
}
