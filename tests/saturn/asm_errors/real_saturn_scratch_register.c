// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'r0' is a real HP Saturn register this backend doesn't model
// EXPECT_ERROR_TEXT: in 'mov a, r0'
// rcc rejects this asm block: the real Saturn's R0-R4 scratch registers aren't modeled.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        mov a, r0
    }
#endif
    return 0;
}
