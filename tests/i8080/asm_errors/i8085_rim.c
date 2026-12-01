// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rim' isn't an 8080 instruction - it exists only on the 8085
// rcc rejects this asm block: RIM is an 8085 addition.
int main() {
#if defined(__8080__)
    asm {
        nop
        rim
        nop
    }
#endif
    return 0;
}
