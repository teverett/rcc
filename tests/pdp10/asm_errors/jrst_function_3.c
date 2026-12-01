// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: jrst' function 03 doesn't exist on the KL10
// rcc rejects this asm block: JRST 3, executes as an MUUO on the KL10.
int main() {
#if defined(__PDP10__)
    asm {
        jrst 3,0100
    }
#endif
    return 0;
}
