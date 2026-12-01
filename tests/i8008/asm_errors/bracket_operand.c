// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: bracketed memory operands aren't part of this target's dialect
// rcc rejects this asm block: 8008 memory access is only through H,L.
int main() {
#if defined(__8008__)
    asm {
        hlt
        mov a, [5]
        hlt
    }
#endif
    return 0;
}
