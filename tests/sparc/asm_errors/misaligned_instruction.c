// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: instruction at misaligned address
// rcc rejects this asm block: an instruction after an odd-sized db.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        db 1
        nop
    }
#endif
    return 0;
}
