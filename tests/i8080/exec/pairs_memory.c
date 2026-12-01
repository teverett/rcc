// Register-pair arithmetic and every memory-addressing form, on a real 8080 core: DAD's carry out,
// INX/DCX wrapping without touching flags, LDAX/STAX through BC and DE, MOV/MVI/INR/DCR on M,
// LDA/STA and LHLD/SHLD. Result: 1 (DAD's carry) + 2 (the wrap check) + 100 + 50 + 75 (the
// three bytes read back from memory) = 228.
// EXPECT: 228
int r;
int w;
unsigned char buf[4];

int main() {
#if defined(__8080__)
    asm {
        lxi h, 0xffff
        lxi d, 1
        dad d
        mvi a, 0
        aci 0
        mov c, a
        lxi h, 0
        dcx h
        inx h
        inx h
        dcx h
        mov a, h
        ora l
        jnz pm_1
        inr c
        inr c
pm_1:
        mov a, c
        sta g_r
        lxi b, g_buf
        mvi a, 100
        stax b
        lxi d, g_buf+1
        mvi a, 50
        stax d
        lxi h, g_buf+2
        mvi m, 74
        inr m
        dcr m
        inr m
        mov e, m
        ldax b
        add e
        mov e, a
        lxi h, g_buf+1
        xchg
        ldax d
        xchg
        add e
        mov e, a
        mvi d, 0
        lhld g_r
        dad d
        shld g_w
        lhld g_w
        shld g_r
    }
#endif
    return r;
}
