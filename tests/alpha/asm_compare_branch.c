// EXPECT: 7
// An asm block uses a compare result to take a conditional branch over a label, with
// three-register operate instructions in standard Alpha operand order (ra, rb, rc).
int r;

int main() {
    r = 0;
    asm {
        lda t0, 3(zero)
        lda t1, 9(zero)
        cmpult t0, t1, t2
        beq t2, asm_skip
        ornot zero, t0, t3
        subq zero, t3, t3
        addq t3, t0, t0
    asm_skip:
        ldah t1, g_r(zero)
        lda t1, g_r(t1)
        stl t0, 0(t1)
    }
    return r;
}
