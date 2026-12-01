// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldd': displacement out of range 0..63
// rcc rejects this asm block: ldd's displacement is 6 bits.
int main() {
#if defined(__AVR__)
    asm {
        nop
        ldd r0, 64(r28)
        nop
    }
#endif
    return 0;
}
