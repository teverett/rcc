// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lfsr' belongs to the enhanced mid-range/PIC18
// EXPECT_ERROR_TEXT: in 'lfsr 0, 0x20'
// rcc rejects this asm block: LFSR is a PIC18 instruction; this core loads FSR with MOVWF.
int main() {
#if defined(__PIC16__)
    asm {
        lfsr 0, 0x20
        nop
    }
#endif
    return 0;
}
