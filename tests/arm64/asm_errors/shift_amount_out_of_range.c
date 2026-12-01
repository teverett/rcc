// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lsl' shift amount 32 is out of range 0..31 in 'lsl w0, w1, 32'
// rcc rejects this asm block: a 32-bit lsl shifts by 0-31.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        lsl w0, w1, 32
        nop
main_done:
    }
#endif
    return 0;
}
