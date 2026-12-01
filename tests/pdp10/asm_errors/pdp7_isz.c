// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'isz'
// rcc rejects this asm block: ISZ is the PDP-7/PDP-8's; the PDP-10 has AOS/AOSE.
int main() {
#if defined(__PDP10__)
    asm {
        isz 0100
    }
#endif
    return 0;
}
