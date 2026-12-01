// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: symbol 'Ldup' is defined more than once
// rcc rejects this asm block: A label may be defined only once.
int main() {
#if defined(__65C02__)
    asm {
    Ldup:
        nop
        Ldup: nop
    }
#endif
    return 0;
}
