// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: qualifier 'v' isn't valid for 'addt'
// rcc rejects this asm block: a trap qualifier addt does not have.
int main() {
#if defined(__alpha__)
    asm {
        nop
        addt/v f1,f2,f3
        nop
    }
#endif
    return 0;
}
