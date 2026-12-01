// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'clr'
// rcc rejects this asm block: CLR is the PDP-11's; the PDP-10 has SETZ/SETZM.
int main() {
#if defined(__PDP10__)
    asm {
        clr 1
    }
#endif
    return 0;
}
