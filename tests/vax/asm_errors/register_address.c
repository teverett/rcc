// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a register has no address
// rcc rejects this asm block: MOVAB needs an address, and a register has none.
int main() {
#if defined(__VAX__)
    asm {
        movab r1,r0
    }
#endif
    return 0;
}
