// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: outside a displacement's range
// rcc rejects this asm block: a displacement holds at most 2^29-1.
int main() {
#if defined(__NS32K__)
    asm {
        movd 0x20000000(r1), r0
    }
#endif
    return 0;
}
