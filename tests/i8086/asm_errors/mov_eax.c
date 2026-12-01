// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'eax' is an 80386 register
// TARGET: 8086
// rcc rejects this asm block (mov eax).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov eax, 1
    }
#endif
    return 0;
}
