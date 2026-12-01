// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'bit' isn't an 8080 instruction
// rcc rejects this asm block: the CB-prefixed bit instructions are Z80-only.
int main() {
#if defined(__8080__)
    asm {
        nop
        bit 3, a
        nop
    }
#endif
    return 0;
}
