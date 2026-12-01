// EXPECT: 37
// jal's delay slot runs before the callee's first instruction, the return address skips the
// slot, and jr's own delay slot runs before control returns.
int r;
int main() {
#if defined(__R10000__)
    asm {
        li t0,1
        jal dc_fn
        addiu t0,t0,2
        b dc_done
        nop
dc_fn:
        sll t1,t0,3
        sll t0,t0,1
        addu t0,t0,t1
        jr ra
        addiu t0,t0,7
dc_done:
        la t2,g_r
        sw t0,0(t2)
    }
#endif
    return r;
}
