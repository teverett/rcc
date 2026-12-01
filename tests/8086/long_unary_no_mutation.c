// EXPECT: 1
// -x, ~x, x >> n and x << n on a `long` variable yield a new value and leave x unchanged.
int main() {
    long a = 5;
    long b = -a;
    long c = ~a;
    long d = a << 3;
    long e = a >> 1;
    if (a != 5) return 0;
    if (b != -5 || c != -6 || d != 40 || e != 2) return 0;
    unsigned long u = 0x12345678UL;
    unsigned long h = u >> 16;
    if (u != 0x12345678UL || h != 0x1234UL) return 0;
    return 1;
}
