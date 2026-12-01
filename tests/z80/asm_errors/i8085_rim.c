// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rim' isn't a Z80 instruction - it exists only on the 8085
// rcc rejects this asm block: the 8085's RIM.
int main() {
#if defined(__Z80__)
    asm {
        nop
        rim
        nop
    }
#endif
    return 0;
}
