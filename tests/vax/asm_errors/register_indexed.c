// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a register can't be indexed
// rcc rejects this asm block: register mode can't be an index base.
int main() {
#if defined(__VAX__)
    asm {
        movl r1[r2],r0
    }
#endif
    return 0;
}
