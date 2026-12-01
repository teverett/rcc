// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'dcm' isn't an 8008 instruction - the 8008 can't decrement memory
// rcc rejects this asm block: DCM would be 0x39, which is undefined.
int main() {
#if defined(__8008__)
    asm {
        hlt
        dcm
        hlt
    }
#endif
    return 0;
}
