// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a literal or immediate can't be indexed
// rcc rejects this asm block: a literal can't be an index base.
int main() {
#if defined(__VAX__)
    asm {
        movl #5[r2],r0
    }
#endif
    return 0;
}
