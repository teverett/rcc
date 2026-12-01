// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'djnz' isn't an 8080 instruction
// rcc rejects this asm block: DJNZ is Z80-only.
int main() {
#if defined(__8080__)
    asm {
        nop
        djnz 0
        nop
    }
#endif
    return 0;
}
