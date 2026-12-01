// EXPECT: 42
// A `long long` result travels in R0..R3; every word must survive the call.
long long twice(long long x) { return x + x; }
int main() {
    long long v = twice(0x0001000200030004LL);
    if ((int)v != 8) return 1;
    if ((int)(v >> 16) != 6) return 2;
    if ((int)(v >> 32) != 4) return 3;
    if ((int)(v >> 48) != 2) return 4;
    return 42;
}
