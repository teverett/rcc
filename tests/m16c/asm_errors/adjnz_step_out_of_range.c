// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'adjnz' step 9 is out of range (-8..7)
// rcc rejects this asm block: ADJNZ's step is -8..7.
int main() {
#if defined(__M16C__)
    asm {
        nop
        Lx: adjnz.w 9,r0,Lx
        nop
    }
#endif
    return 0;
}
