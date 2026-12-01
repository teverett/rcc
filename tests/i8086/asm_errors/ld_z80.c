// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'ld'
// TARGET: 8086
// rcc rejects this asm block (ld Z80).
int main() {
#if defined(__8086__)
    asm {
        nop
        ld a, b
    }
#endif
    return 0;
}
