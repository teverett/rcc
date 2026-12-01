// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: isn't word-aligned
// rcc rejects this asm block: an absolute branch to a misaligned address.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        ba 0x102
        nop
    Pdone:
    }
#endif
    return 0;
}
