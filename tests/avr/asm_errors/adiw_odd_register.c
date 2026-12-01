// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'adiw': register must be r24, r26, r28 or r30, not 'r25'
// rcc rejects this asm block: adiw needs the low half of an upper register pair.
int main() {
#if defined(__AVR__)
    asm {
        nop
        adiw r25, 1
        nop
    }
#endif
    return 0;
}
