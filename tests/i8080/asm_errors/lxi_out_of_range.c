// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lxi': value 65536 doesn't fit in 16 bits (-32768..65535)
// rcc rejects this asm block: 65536 doesn't fit in 16 bits.
int main() {
#if defined(__8080__)
    asm {
        nop
        lxi d, 0x10000
        nop
    }
#endif
    return 0;
}
