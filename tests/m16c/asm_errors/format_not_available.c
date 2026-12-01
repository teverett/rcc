// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sub.w:q': :q isn't a format of 'sub'
// rcc rejects this asm block: SUB has no :Q format.
int main() {
#if defined(__M16C__)
    asm {
        nop
        sub.w:q 1,r0
        nop
    }
#endif
    return 0;
}
