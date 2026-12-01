// EXPECT: 1015
// A taken branch's delay-slot instruction executes before the branch takes effect; the
// instruction after the slot is skipped. An untaken branch runs its slot, then falls through.
int r;
int main() {
#if defined(__R10000__)
    asm {
        li t0,5
        beq zero,zero,ds_skip
        addiu t0,t0,10
        addiu t0,t0,100
ds_skip:
        li t1,1
        beq t1,zero,ds_never
        addiu t0,t0,400
        addiu t0,t0,600
ds_never:
        la t2,g_r
        sw t0,0(t2)
    }
#endif
    return r;
}
