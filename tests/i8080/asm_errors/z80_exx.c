// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'exx' isn't an 8080 instruction
// rcc rejects this asm block: the 8080 has no alternate register set.
int main() {
#if defined(__8080__)
    asm {
        nop
        exx
        nop
    }
#endif
    return 0;
}
