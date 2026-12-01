// EXPECT: 42
// A `long` returned from a call keeps both words: the caller pushes the callee's R1 (high word)
// and R0 (low word) back as the expression's value.
long make(int hi, int lo) {
    long v = hi;
    v = v << 16;
    return v + lo;
}
long pass_through(long x) { return x; }
int main() {
    long a = pass_through(0x12345L);
    if (a != 0x12345L) return 1;
    if ((int)(a >> 16) != 1) return 2;
    if ((int)a != 0x2345) return 3;
    return 42;
}
