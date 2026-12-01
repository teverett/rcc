// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov' immediate 0x123456789 can't be encoded in one instruction (not a 16-bit chunk, its inverse, or a bitmask immediate) in 'mov x0, 0x123456789'
// rcc rejects this asm block: mov needs a 16-bit chunk, its inverse, or a bitmask immediate.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        mov x0, 0x123456789
        nop
main_done:
    }
#endif
    return 0;
}
