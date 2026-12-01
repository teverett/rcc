// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 0x101 can't be encoded as a rotated 8-bit constant
// rcc rejects this asm block: a constant with no rotated 8-bit form.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        add r0, r1, 0x101
        nop
    }
#endif
    return 0;
}
