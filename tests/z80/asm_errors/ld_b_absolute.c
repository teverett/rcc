// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: only with a, hl, bc, de, sp, ix or iy
// rcc rejects this asm block: LD B,(nn), which doesn't exist.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld b, [0x4000]
        nop
    }
#endif
    return 0;
}
