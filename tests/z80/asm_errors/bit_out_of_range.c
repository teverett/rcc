// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'set': bit 8 is out of range (0-7)
// rcc rejects this asm block: a bit number out of range.
int main() {
#if defined(__Z80__)
    asm {
        nop
        set 8, a
        nop
    }
#endif
    return 0;
}
