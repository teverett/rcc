// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'ldai' value 65536 doesn't fit in 16 bits
// rcc rejects this asm block: An immediate value must fit in 16 bits (its low or high byte is used).
int main() {
#if defined(__65C02__)
    asm {
        ldai 65536
    }
#endif
    return 0;
}
