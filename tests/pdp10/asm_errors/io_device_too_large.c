// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a multiple of 4 from 0 to 0774
// rcc rejects this asm block: Device codes stop at 0774.
int main() {
#if defined(__PDP10__)
    asm {
        coni 01000,0
    }
#endif
    return 0;
}
