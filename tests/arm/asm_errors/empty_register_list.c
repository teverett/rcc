// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs at least one register
// rcc rejects this asm block: a block transfer needs at least one register.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldm r0
        nop
    }
#endif
    return 0;
}
