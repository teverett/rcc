// EXPECT: 511
//
// 64-bit multiply, divide and modulo (the runtime's __mul64/__udivmod64/__sdivmod64), with
// operands and results that need both 32-bit halves, signed division truncating toward zero,
// and unsigned operands above the signed range.
long long mul(long long a, long long b) { return a * b; }
long long dv(long long a, long long b) { return a / b; }
long long md(long long a, long long b) { return a % b; }
unsigned long long udv(unsigned long long a, unsigned long long b) { return a / b; }
unsigned long long umd(unsigned long long a, unsigned long long b) { return a % b; }
int main() {
    int r = 0;
    if (mul(3, 4) == 12) r |= 1;
    if (mul(0x100000000LL, 0x10) == 0x1000000000LL) r |= 2;
    if (mul(-3, 0x100000001LL) == -0x300000003LL) r |= 4;
    if (mul(0xFFFFFFFFLL, 0xFFFFFFFFLL) == 0xFFFFFFFE00000001LL) r |= 8;
    if (dv(-7, 2) == -3 && md(-7, 2) == -1) r |= 16;
    if (dv(7, -2) == -3 && md(7, -2) == 1 && dv(-8, -2) == 4) r |= 32;
    if (dv(0x1000000005LL, 0x10) == 0x100000000LL && md(0x1000000005LL, 0x10) == 5) r |= 64;
    if (udv(0xFFFFFFFFFFFFFFFFULL, 3) == 0x5555555555555555ULL) r |= 128;
    if (umd(0xFFFFFFFFFFFFFFFFULL, 10) == 5 && udv(5, 0x100000000ULL) == 0) r |= 256;
    return r;
}
