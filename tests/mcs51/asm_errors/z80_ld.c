// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unknown instruction 'ld'
// EXPECT_ERROR_TEXT: in 'ld a, b'
// rcc rejects this asm block: 'ld' is a Z80/8080-family mnemonic, not an MCS-51 one.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        ld a, b
        nop
    }
#endif
    return 0;
}
