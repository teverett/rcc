// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'xba'
// rcc rejects this asm block: XBA is a 65C816 instruction, not a W65C02S one.
int main() {
#if defined(__65C02__)
    asm {
        nop
        xba
    }
#endif
    return 0;
}
