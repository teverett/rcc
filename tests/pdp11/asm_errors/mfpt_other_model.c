// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a PDP-11/70 instruction
// rcc rejects this asm block: MFPT arrived with the 11/24 and 11/44.
int main() {
#if defined(__PDP11__)
    asm {
        mfpt
    }
#endif
    return 0;
}
