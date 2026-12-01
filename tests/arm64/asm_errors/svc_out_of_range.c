// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'svc' immediate 65536 is out of range 0..65535 in 'svc 0x10000'
// rcc rejects this asm block: svc takes a 16-bit immediate.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        svc 0x10000
        nop
main_done:
    }
#endif
    return 0;
}
