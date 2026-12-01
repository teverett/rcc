// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: branch prediction hints
// rcc rejects this asm block: a branch-prediction suffix.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        beq+ Pdone
        nop
    Pdone:
    }
#endif
    return 0;
}
