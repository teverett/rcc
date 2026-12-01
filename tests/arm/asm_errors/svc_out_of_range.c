// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of range 0..16777215
// rcc rejects this asm block: svc's comment field is 24 bits.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        svc 0x1000000
        nop
    }
#endif
    return 0;
}
