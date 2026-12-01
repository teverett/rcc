// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'r2' can't be a base register
// rcc rejects this asm block: only A0, A1, SB, FB and SP address memory.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w [r2+4],r0
        nop
    }
#endif
    return 0;
}
