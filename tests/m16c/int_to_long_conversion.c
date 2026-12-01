// EXPECT: 42
// Widening an `int` to `long` keeps the value in the low word and puts the sign fill in the
// high word, for a local, an argument and a negative value.
long id(long x) { return x; }
int main() {
    int i = 1000;
    int n = -2;
    long a = i;
    long b = id(n);
    if (a != 1000) return 1;
    if (b != -2) return 2;
    if ((int)(b >> 16) != -1) return 3;
    unsigned int u = 0xFFFF;
    long c = u;
    if (c != 65535L) return 4;
    return 42;
}
