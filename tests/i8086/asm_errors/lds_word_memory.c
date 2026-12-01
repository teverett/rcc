// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: loads a far pointer
// TARGET: 8086
// rcc rejects this asm block (lds word memory).
int main() {
#if defined(__8086__)
    asm {
        nop
        lds si, word [bx]
    }
#endif
    return 0;
}
