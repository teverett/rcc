// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'setb a' doesn't exist
// EXPECT_ERROR_TEXT: in 'setb a'
// rcc rejects this asm block: SETB works on bits, not on A.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        setb a
        nop
    }
#endif
    return 0;
}
