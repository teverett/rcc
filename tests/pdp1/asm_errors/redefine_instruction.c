// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sza' is an instruction name and can't be redefined
// rcc rejects this asm block: instruction names are reserved.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        sza = 5
        hlt
    }
#endif
    return 0;
}
