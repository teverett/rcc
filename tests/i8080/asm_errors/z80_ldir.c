// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldir' isn't an 8080 instruction
// rcc rejects this asm block: the ED-prefixed block instructions are Z80-only.
int main() {
#if defined(__8080__)
    asm {
        nop
        ldir
        nop
    }
#endif
    return 0;
}
