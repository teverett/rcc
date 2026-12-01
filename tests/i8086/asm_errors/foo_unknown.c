// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'foo'
// TARGET: 8086
// rcc rejects this asm block (foo unknown).
int main() {
#if defined(__8086__)
    asm {
        nop
        foo ax
    }
#endif
    return 0;
}
