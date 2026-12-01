// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: short literal 64 is outside 0..63
// rcc rejects this asm block: a short literal holds 0..63.
int main() {
#if defined(__VAX__)
    asm {
        movl S^#64,r0
    }
#endif
    return 0;
}
