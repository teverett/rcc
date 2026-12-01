// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'acc' is a byte address; name one of its bits as acc.N
// EXPECT_ERROR_TEXT: in 'clr acc'
// rcc rejects this asm block: CLR bit needs a bit, and ACC is a byte (CLR A clears it).
int main() {
#if defined(__MCS51__)
    asm {
        nop
        clr acc
        nop
    }
#endif
    return 0;
}
