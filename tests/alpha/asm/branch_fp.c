// Alpha floating-point conditional branches.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0xC43FFFFF 0xC83FFFFF 0xCC3FFFFF 0xD43FFFFF 0xD83FFFFF 0xDC3FFFFF
int main() {
#if defined(__alpha__)
    asm {
        branch_fp_0: fbeq f1,branch_fp_0
        branch_fp_1: fblt f1,branch_fp_1
        branch_fp_2: fble f1,branch_fp_2
        branch_fp_3: fbne f1,branch_fp_3
        branch_fp_4: fbge f1,branch_fp_4
        branch_fp_5: fbgt f1,branch_fp_5
    }
#endif
    return 0;
}
