// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: jrst' function 017 doesn't exist
// rcc rejects this asm block: JRST 17, executes as an MUUO on the KL10.
int main() {
#if defined(__PDP10__)
    asm {
        jrst 017,0100
    }
#endif
    return 0;
}
