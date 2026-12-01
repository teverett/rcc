// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jp': address 0x10000 is outside the Z80's 64KB address space
// rcc rejects this asm block: an address past 64KB.
int main() {
#if defined(__Z80__)
    asm {
        nop
        jp 0x10000
        nop
    }
#endif
    return 0;
}
