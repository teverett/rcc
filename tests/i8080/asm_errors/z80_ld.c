// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld' isn't an 8080 instruction - it's a Z80 mnemonic
// rcc rejects this asm block: LD is the Z80's spelling of MOV/MVI/LXI.
int main() {
#if defined(__8080__)
    asm {
        nop
        ld a, b
        nop
    }
#endif
    return 0;
}
