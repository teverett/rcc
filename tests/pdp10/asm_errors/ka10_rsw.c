// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: instruction of the KA10 and KI10
// rcc rejects this asm block: RSW (read console switches) exists only on the KA10 and KI10.
int main() {
#if defined(__PDP10__)
    asm {
        rsw 0100
    }
#endif
    return 0;
}
