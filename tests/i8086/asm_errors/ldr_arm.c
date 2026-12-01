// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'ldr'
// TARGET: 8086
// rcc rejects this asm block (ldr ARM).
int main() {
#if defined(__8086__)
    asm {
        nop
        ldr r0, [r1]
    }
#endif
    return 0;
}
