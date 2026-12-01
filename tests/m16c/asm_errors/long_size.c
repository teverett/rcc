// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov.l': .l isn't a valid size here
// rcc rejects this asm block: the M16C has no 32-bit MOV.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.l 1,r0
        nop
    }
#endif
    return 0;
}
