// The 8080's P flag is parity after every arithmetic and logical operation (the Z80 reuses it as
// overflow after ADD/SUB), checked with JPE/JPO, CPE/CPO and RPE/RPO on a real 8080 core.
// 0x7f + 1 = 0x80 and 0x80 - 0x7f = 1 have odd parity (and both set the Z80's overflow instead);
// 3 has even parity. Result 1 + 1 + 2 (CPO, returning through RPO) + 3 (CPE, through RPE) = 7.
// EXPECT: 7
int r;

int main() {
#if defined(__8080__)
    asm {
        lxi h, 0
        mvi a, 0x7f
        adi 1
        jpe par_wrong1
        inx h
par_wrong1:
        mvi a, 3
        ora a
        jpo par_wrong2
        inx h
par_wrong2:
        mvi a, 0x80
        sui 0x7f
        cpo par_odd
        mvi a, 3
        ana a
        cpe par_even
        shld g_r
        jmp par_done
par_odd:
        inx h
        inx h
        rpo
        lxi h, 200
        ret
par_even:
        inx h
        inx h
        inx h
        rpe
        lxi h, 100
        ret
par_done:
    }
#endif
    return r;
}
