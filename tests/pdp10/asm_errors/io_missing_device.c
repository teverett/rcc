// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs a device and an address
// rcc rejects this asm block: CONO needs a device and E.
int main() {
#if defined(__PDP10__)
    asm {
        cono 0100
    }
#endif
    return 0;
}
