// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'set' expands to two instructions here, so it can't fill the delay slot of 'ba'
// rcc rejects this asm block: a two-instruction set in a delay slot.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        sk_1: ba sk_1
        set 0x12345678,%o0
    }
#endif
    return 0;
}
