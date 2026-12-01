// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'frob'
// rcc rejects this asm block: frob isn't a PDP-10 instruction.
int main() {
#if defined(__PDP10__)
    asm {
        movei 1,1
        frob 1,2
    }
#endif
    return 0;
}
