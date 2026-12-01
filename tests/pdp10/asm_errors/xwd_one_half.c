// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: takes two halves
// rcc rejects this asm block: XWD needs both halves.
int main() {
#if defined(__PDP10__)
    asm {
        xwd 1
    }
#endif
    return 0;
}
