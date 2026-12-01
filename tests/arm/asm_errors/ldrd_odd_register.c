// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs an even first register
// rcc rejects this asm block: ldrd needs an even/odd register pair.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldrd r1, r2, [r3]
        nop
    }
#endif
    return 0;
}
