// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: an immediate ('5') can't be a destination
// rcc rejects this asm block: an immediate isn't writable.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w r0,5
        nop
    }
#endif
    return 0;
}
