// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: has no PC-relative label form
// rcc rejects this asm block: stores have no PC-relative form.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        str r0, L0
        L0:
        nop
    }
#endif
    return 0;
}
