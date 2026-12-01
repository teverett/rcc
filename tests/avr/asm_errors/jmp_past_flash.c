// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmp': target 0x8000 is outside the ATmega328P's 32 KB flash
// rcc rejects this asm block: the ATmega328P has 32 KB of flash.
int main() {
#if defined(__AVR__)
    asm {
        nop
        jmp 0x8000
        nop
    }
#endif
    return 0;
}
