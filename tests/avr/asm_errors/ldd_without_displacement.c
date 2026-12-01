// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldd' needs a displacement
// rcc rejects this asm block: ldd needs a displacement.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ldd r0, (r28)
        nop
    }
#endif
    return 0;
}
