// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a PDP-11/70 instruction
// rcc rejects this asm block: MTPS is on the LSI-11/11/03/11/04/11/23/11/34A, not the 11/70.
int main() {
#if defined(__PDP11__)
    asm {
        mtps #0340
    }
#endif
    return 0;
}
