// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'po' isn't a condition 'jr' can test (nz, z, nc, c)
// rcc rejects this asm block: JR with a condition it lacks.
int main() {
#if defined(__Z80__)
    asm {
        nop
        jr po, 0
        nop
    }
#endif
    return 0;
}
