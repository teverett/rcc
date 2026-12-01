// EXPECT: 1
// Parrot comparison ops in asm { }. isgt/isge have no integer variants of their own; IMCC
// selects islt/isle with the operands swapped, and so does rcc's check.
int r_eq;
int r_ne;
int r_lt;
int r_le;
int r_gt;
int r_ge;
int r_cmp;

int main() {
#ifdef __PARROTVM__
    asm {
        set $I0, 3
        set $I1, 5
        iseq $I2, $I0, 3
        set mem[1], $I2
        isne $I2, $I0, $I1
        set mem[5], $I2
        islt $I2, $I1, $I0
        set mem[9], $I2
        isle $I2, $I0, $I0
        set mem[13], $I2
        isgt $I2, $I1, $I0
        set mem[17], $I2
        isge $I2, $I0, $I1
        set mem[21], $I2
        cmp $I2, $I0, $I1
        set mem[25], $I2
    }
#endif
    if (r_eq != 1) return 10;
    if (r_ne != 1) return 11;
    if (r_lt != 0) return 12;
    if (r_le != 1) return 13;
    if (r_gt != 1) return 14;
    if (r_ge != 0) return 15;
    if (r_cmp != -1) return 16;
    return 1;
}
