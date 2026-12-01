// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a PDP-11/70 instruction
// rcc rejects this asm block: FADD is the 11/35/40 FIS option, not FP11.
int main() {
#if defined(__PDP11__)
    asm {
        fadd r1
    }
#endif
    return 0;
}
