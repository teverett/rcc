// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a PDP-11/70 instruction
// rcc rejects this asm block: CSM is an 11/44 instruction.
int main() {
#if defined(__PDP11__)
    asm {
        csm (r0)
    }
#endif
    return 0;
}
