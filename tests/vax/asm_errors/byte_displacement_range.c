// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: doesn't fit in a byte (B^)
// rcc rejects this asm block: 200 doesn't fit a byte displacement.
int main() {
#if defined(__VAX__)
    asm {
        movl B^200(r1),r0
    }
#endif
    return 0;
}
