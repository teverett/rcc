// EXPECT: 1
// Parrot integer arithmetic ops in asm { }, run for real: globals live in `mem` from address 1
// up in declaration order, an int taking 4 addresses. mod rounds toward negative infinity, unlike C's %.
int r_add;
int r_sub;
int r_mul;
int r_div;
int r_mod;
int r_neg;
int r_abs;
int r_inc;

int main() {
#ifdef __PARROTVM__
    asm {
        set $I0, 40
        add $I1, $I0, 2
        set mem[1], $I1
        sub $I1, $I0, 50
        set mem[5], $I1
        set $I2, 6
        mul $I2, $I2, 7
        set mem[9], $I2
        set $I3, -7
        div $I4, $I3, 2
        set mem[13], $I4
        mod $I4, $I3, 2
        set mem[17], $I4
        neg $I5, $I0
        set mem[21], $I5
        abs $I5, $I3
        set mem[25], $I5
        set $I6, 9
        inc $I6
        inc $I6
        dec $I6
        set mem[29], $I6
    }
#endif
    if (r_add != 42) return 10;
    if (r_sub != -10) return 11;
    if (r_mul != 42) return 12;
    if (r_div != -3) return 13;
    if (r_mod != 1) return 14;
    if (r_neg != -40) return 15;
    if (r_abs != 7) return 16;
    if (r_inc != 10) return 17;
    return 1;
}
