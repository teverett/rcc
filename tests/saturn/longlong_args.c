// EXPECT: 15
//
// 64-bit arguments mixed with int arguments keep both 32-bit halves, in either position, and a
// 64-bit return value carries its high half back.
long long add3(long long a, int b, long long c) { return a + b + c; }
long long pick(int which, long long x, long long y) {
    if (which) return y;
    return x;
}
long long shiftUp(int v) { return (long long)v + 0x700000000LL; }
int main() {
    int r = 0;
    if (add3(0x100000000LL, 5, 0x200000000LL) == 0x300000005LL) r |= 1;
    if (add3(-1, -1, 0x100000000LL) == 0xFFFFFFFELL) r |= 2;
    if (pick(1, 0x111111111LL, 0x222222222LL) == 0x222222222LL) r |= 4;
    if (shiftUp(-1) == 0x6FFFFFFFFLL) r |= 8;
    return r;
}
