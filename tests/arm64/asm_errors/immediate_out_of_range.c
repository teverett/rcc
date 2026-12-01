// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'add' immediate 4097 is out of range 0..4095 (optionally shifted left by 12) in 'add x0, x1, 4097'
// rcc rejects this asm block: add takes a 12-bit immediate, optionally shifted left by 12.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        add x0, x1, 4097
        nop
main_done:
    }
#endif
    return 0;
}
