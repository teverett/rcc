// EXPECT: 55
// Parrot branch ops and labels in asm { }: a loop summing 1..10, with each conditional
// branch form taken once.
int sum;

int main() {
#ifdef __PARROTVM__
    asm {
        set $I0, 0
        set $I1, 1
    top:
        add $I0, $I0, $I1
        inc $I1
        le $I1, 10, top
        eq $I0, 55, ok1
        branch bad
    ok1:
        ne $I0, 0, ok2
        branch bad
    ok2:
        lt $I1, 100, ok3
        branch bad
    ok3:
        gt $I1, 10, ok4
        branch bad
    ok4:
        ge $I1, 11, ok5
        branch bad
    ok5:
        if $I0, ok6
        branch bad
    ok6:
        set $I2, 0
        unless $I2, done
    bad:
        set $I0, -1
    done:
        set mem[1], $I0
    }
#endif
    return sum;
}
