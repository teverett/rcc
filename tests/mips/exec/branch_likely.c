// EXPECT: 1010
// A branch-likely instruction nullifies its delay slot when the branch is not taken and runs it
// when taken; an ordinary branch always runs its slot.
int r;
int main() {
#if defined(__R10000__)
    asm {
        li t0,0
        li t1,1
        bnel t1,t1,bl_a
        addiu t0,t0,1
bl_a:
        beql t1,t1,bl_b
        addiu t0,t0,10
        addiu t0,t0,100
bl_b:
        bne t1,t1,bl_c
        addiu t0,t0,1000
bl_c:
        la t2,g_r
        sw t0,0(t2)
    }
#endif
    return r;
}
