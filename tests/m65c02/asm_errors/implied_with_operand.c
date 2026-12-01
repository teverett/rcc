// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'phx' takes no operand
// rcc rejects this asm block: PHX is implied; it takes no operand.
int main() {
#if defined(__65C02__)
    asm {
        nop
        phx 0x12
    }
#endif
    return 0;
}
