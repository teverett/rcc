// EXPECT: 1
// The value of a `long` assignment is usable directly: as a return value, a call argument and a
// comparison operand.
long g;
long twice(long v) { return v + v; }
long set(long v) { return g = v; }
int main() {
    if (set(65537) != 65537 || g != 65537) return 0;
    if (twice(g = 40000) != 80000) return 0;
    if ((g = -1) >= 0) return 0;
    return 1;
}
