// A `long` shifted by a count whose own evaluation does `long` arithmetic (a conversion from
// `long`, a call returning `long`) keeps the value being shifted: one point per check.
// EXPECT: 4
long two = 2;

long less_three(long x) {
    long t = x * 1;
    return t - 3;
}

int main() {
    int ok = 0;
    long v = 5;
    long r = v << (int)two;
    ok = ok + (r == 20);
    r = v << (int)less_three(6);
    ok = ok + (r == 40);
    r = (v * 1000) >> (int)(two + 1);
    ok = ok + (r == 625);
    unsigned long u = 0x80000000UL;
    u = u >> (int)less_three(34);
    ok = ok + (u == 1);
    return ok;
}
