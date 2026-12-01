// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'lxi'
// TARGET: 8086
// rcc rejects this asm block (lxi 8080).
int main() {
#if defined(__8086__)
    asm {
        nop
        lxi h, 0x1234
    }
#endif
    return 0;
}
