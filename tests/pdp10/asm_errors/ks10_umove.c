// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: instruction of the KS10
// rcc rejects this asm block: UMOVE is the KS10's; the pdp10 target is a KL10.
int main() {
#if defined(__PDP10__)
    asm {
        umove 1,0100
    }
#endif
    return 0;
}
