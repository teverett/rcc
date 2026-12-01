// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'beq' target out of range (200 bytes
// rcc rejects this asm block: A relative branch reaches -128..127 bytes.
int main() {
#if defined(__65C02__)
    asm {
        beq Lfar
        times (200) db 0
    Lfar:
    }
#endif
    return 0;
}
