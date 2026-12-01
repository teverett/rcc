// EXPECT: 1
// A `long` shift whose count comes from a call that itself does `long` arithmetic: the shifted
// value is still intact once the count is known.
long base = 5;
int count(long x) { return (int)(x - 70000); }
int main() {
    long r = base << count(70003);
    if (r != 40) return 0;
    long s = (base * 1000) >> count(70000 + 2);
    if (s != 1250) return 0;
    return 1;
}
