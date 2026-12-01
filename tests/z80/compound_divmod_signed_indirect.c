// `/=` and `%=` through a pointer and on an array element use signed division for signed
// operands and unsigned division when the right operand is unsigned: one point per check.
// EXPECT: 5
int a[3] = {-20, 17, -5};

int main() {
    int ok = 0;
    int *p = &a[0];
    unsigned u = 2;
    *p /= 3;
    ok = ok + (a[0] == -6);
    a[1] %= -5;
    ok = ok + (a[1] == 2);
    p[2] /= -5;
    ok = ok + (a[2] == 1);
    a[0] = -6;
    a[0] /= u;
    ok = ok + (a[0] == 32765);
    a[0] = -6;
    a[0] %= u;
    ok = ok + (a[0] == 0);
    return ok;
}
