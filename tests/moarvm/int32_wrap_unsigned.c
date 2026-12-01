// EXPECT: 1
// unsigned int wraps modulo 2^32: 0u - 1 is 4294967295, a large unsigned int compares above
// a small one, and unsigned division/right shift see the full 32-bit value.
unsigned idu(unsigned v) { return v; }

int main() {
    unsigned u = idu(0);
    unsigned big;
    long long wide;
    u = u - 1;
    wide = u;
    if (wide != 4294967295LL) return 0;
    big = idu(0xFFFFFFF0u);
    if (!(big > 5u)) return 0;
    if (big / 16u != 268435455u) return 0;
    if (big >> 28 != 15u) return 0;
    if (big + 32u != 16u) return 0;
    u = 0;
    u--;
    if (u != 4294967295u) return 0;
    return 1;
}
