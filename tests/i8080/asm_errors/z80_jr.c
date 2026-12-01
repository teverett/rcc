// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jr' isn't an 8080 instruction - it's a Z80 mnemonic
// rcc rejects this asm block: the 8080 has no relative jump.
int main() {
#if defined(__8080__)
    asm {
        nop
        jr 0
        nop
    }
#endif
    return 0;
}
