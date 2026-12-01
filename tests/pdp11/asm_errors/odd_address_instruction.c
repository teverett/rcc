// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: odd address
// rcc rejects this asm block: An instruction after a lone byte would start at an odd address.
int main() {
#if defined(__PDP11__)
    asm {
        db 1
        nop
    }
#endif
    return 0;
}
