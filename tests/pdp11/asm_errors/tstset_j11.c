// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a PDP-11/70 instruction
// rcc rejects this asm block: TSTSET is a J-11 instruction.
int main() {
#if defined(__PDP11__)
    asm {
        tstset (r1)
    }
#endif
    return 0;
}
