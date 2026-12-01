// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: out of 0..255
// rcc rejects this asm block: an operate literal above 255.
int main() {
#if defined(__alpha__)
    asm {
        nop
        addq t0,256,t2
        nop
    }
#endif
    return 0;
}
