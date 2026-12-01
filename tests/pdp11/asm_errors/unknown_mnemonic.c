// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: FROB isn't a PDP-11 instruction.
int main() {
#if defined(__PDP11__)
    asm {
        frob r1,r2
    }
#endif
    return 0;
}
