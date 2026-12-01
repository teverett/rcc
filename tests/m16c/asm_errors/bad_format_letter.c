// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown format specifier ':x'
// rcc rejects this asm block: the formats are :g/:q/:s/:z.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.w:x r0,r1
        nop
    }
#endif
    return 0;
}
