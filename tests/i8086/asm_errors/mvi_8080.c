// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'mvi'
// TARGET: 8086
// rcc rejects this asm block (mvi 8080).
int main() {
#if defined(__8086__)
    asm {
        nop
        mvi a, 5
    }
#endif
    return 0;
}
