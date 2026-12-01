// EXPECT: 1
// Several `long`-returning calls in one expression, and one as another's argument: each
// result must be kept before the next call returns its own.
long triple(long x) { return x * 3; }
long diff(long x, long y) { return x - y; }

int main() {
    if (triple(100000) + triple(1) != 300003) return 0;
    if (diff(triple(2), diff(10, 4)) != 0) return 0;
    if (triple(5) * triple(7) != 315) return 0;
    if (diff(triple(70000), triple(10000)) != 180000) return 0;
    return 1;
}
