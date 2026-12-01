// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' can't move memory to memory
// rcc rejects this asm block: an addressing-mode combination LD doesn't have.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld [hl], [ix+1]
        nop
    }
#endif
    return 0;
}
