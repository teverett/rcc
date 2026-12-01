// EXPECT: 1
// Parrot bitwise and shift ops in asm { }: shr is arithmetic, lsr is logical.
long long r_band;
long long r_bor;
long long r_bxor;
long long r_shl;
long long r_shr;
long long r_lsr;
long long r_not;

int main() {
#ifdef __PARROTVM__
    asm {
        set $I0, 0xF0
        band $I1, $I0, 0x3C
        set mem[1], $I1
        bor $I1, $I0, 0x0F
        set mem[9], $I1
        bxor $I1, $I0, 0xFF
        set mem[17], $I1
        shl $I1, $I0, 4
        set mem[25], $I1
        set $I2, -16
        shr $I3, $I2, 2
        set mem[33], $I3
        lsr $I3, $I2, 60
        set mem[41], $I3
        not $I4, $I0
        set mem[49], $I4
    }
#endif
    if (r_band != 0x30) return 10;
    if (r_bor != 0xFF) return 11;
    if (r_bxor != 0x0F) return 12;
    if (r_shl != 0xF00) return 13;
    if (r_shr != -4) return 14;
    if (r_lsr != 15) return 15;
    if (r_not != 0) return 16;
    return 1;
}
