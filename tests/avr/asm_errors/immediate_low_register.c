// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'andi': register must be r16-r31, not 'r5'
// rcc rejects this asm block: immediate ALU ops only reach r16-r31.
int main() {
#if defined(__AVR__)
    asm {
        nop
        andi r5, 1
        nop
    }
#endif
    return 0;
}
