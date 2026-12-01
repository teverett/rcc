// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' takes no displacement - use 'ldd'
// rcc rejects this asm block: a displacement needs ldd.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ld r0, 1(r28)
        nop
    }
#endif
    return 0;
}
