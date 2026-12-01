// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: reserved
// rcc rejects this asm block: an unassigned CALL_PAL function.
int main() {
#if defined(__alpha__)
    asm {
        nop
        call_pal 0x40
        nop
    }
#endif
    return 0;
}
