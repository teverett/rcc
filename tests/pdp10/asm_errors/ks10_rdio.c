// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: instruction of the KS10
// rcc rejects this asm block: RDIO is the KS10's unibus in-out instruction.
int main() {
#if defined(__PDP10__)
    asm {
        movei 1,0
        rdio 1,0100
    }
#endif
    return 0;
}
