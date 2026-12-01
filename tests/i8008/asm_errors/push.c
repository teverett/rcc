// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'push' isn't an 8008 instruction - the 8008 has no stack pointer
// rcc rejects this asm block: the 8008 has no stack pointer.
int main() {
#if defined(__8008__)
    asm {
        hlt
        push b
        hlt
    }
#endif
    return 0;
}
