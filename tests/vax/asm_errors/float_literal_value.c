// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't one of the 64 floating short-literal values
// rcc rejects this asm block: 0.1 isn't a floating short literal.
int main() {
#if defined(__VAX__)
    asm {
        movf S^#0.1,r0
    }
#endif
    return 0;
}
