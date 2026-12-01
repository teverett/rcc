// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lds': data address out of range 0..65535
// rcc rejects this asm block: lds's address is 16 bits.
int main() {
#if defined(__AVR__)
    asm {
        nop
        lds r0, 0x10000
        nop
    }
#endif
    return 0;
}
