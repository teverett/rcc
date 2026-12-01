// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of range 0..31
// rcc rejects this asm block: lsl #32 has no encoding.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        mov r0, r1, lsl 32
        nop
    }
#endif
    return 0;
}
