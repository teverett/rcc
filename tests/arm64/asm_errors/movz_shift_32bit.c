// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'movz' shift must be 0 or 16, not 32 in 'movz w0, 1, lsl 32'
// rcc rejects this asm block: a 32-bit movz can only shift by 0 or 16.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        movz w0, 1, lsl 32
        nop
main_done:
    }
#endif
    return 0;
}
