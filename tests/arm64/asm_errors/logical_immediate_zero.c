// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'orr' immediate 0x0 can't be encoded as a logical (bitmask) immediate in 'orr w0, w1, 0'
// rcc rejects this asm block: zero has no bitmask-immediate encoding.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        orr w0, w1, 0
        nop
main_done:
    }
#endif
    return 0;
}
