// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: needs a 16-bit register
// TARGET: 8086
// rcc rejects this asm block (call r8).
int main() {
#if defined(__8086__)
    asm {
        nop
        call al
    }
#endif
    return 0;
}
