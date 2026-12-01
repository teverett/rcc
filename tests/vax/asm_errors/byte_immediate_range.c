// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: doesn't fit in a byte
// rcc rejects this asm block: 256 doesn't fit a byte immediate.
int main() {
#if defined(__VAX__)
    asm {
        movb #256,r0
    }
#endif
    return 0;
}
