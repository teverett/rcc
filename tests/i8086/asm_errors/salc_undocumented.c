// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'salc'
// TARGET: 8086
// rcc rejects this asm block (salc undocumented).
int main() {
#if defined(__8086__)
    asm {
        nop
        salc
    }
#endif
    return 0;
}
