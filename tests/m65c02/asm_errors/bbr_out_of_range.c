// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'bbr2' target out of range (128 bytes
// rcc rejects this asm block: BBRn's displacement counts from the end of the three-byte instruction.
int main() {
#if defined(__65C02__)
    asm {
        bbr2 0x12, Lfar
        times (128) db 0
    Lfar:
    }
#endif
    return 0;
}
