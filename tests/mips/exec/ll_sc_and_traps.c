// EXPECT: 107
// ll/sc perform an atomic increment (sc writes 1 on success); a trap whose condition is false
// and sync fall straight through.
int counter = 100;
int r;
int main() {
#if defined(__R10000__)
    asm {
        la t2,g_counter
        ll t3,0(t2)
        addiu t3,t3,7
        sc t3,0(t2)
        la t4,g_r
        sw t3,0(t4)
        li t5,1
        teq t5,zero
        tne zero,zero
        tgei zero,1
        tlti t5,0
        sync
    }
#endif
    return counter + r - 1;
}
