// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: segment register needs a 16-bit register or memory source
// TARGET: 8086
// rcc rejects this asm block (mov sreg,r8).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov es, al
    }
#endif
    return 0;
}
