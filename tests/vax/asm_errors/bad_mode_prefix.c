// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: isn't a VAX mode prefix
// rcc rejects this asm block: X^ isn't a mode prefix.
int main() {
#if defined(__VAX__)
    asm {
        movl X^5,r0
    }
#endif
    return 0;
}
