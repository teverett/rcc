// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a multiple of 4
// rcc rejects this asm block: Device codes are multiples of 4.
int main() {
#if defined(__PDP10__)
    asm {
        cono 0122,0
    }
#endif
    return 0;
}
