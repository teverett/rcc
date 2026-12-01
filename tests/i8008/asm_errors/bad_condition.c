// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'jfx'
// rcc rejects this asm block: x isn't a condition (c/z/s/p).
int main() {
#if defined(__8008__)
    asm {
        hlt
        jfx 0x100
        hlt
    }
#endif
    return 0;
}
