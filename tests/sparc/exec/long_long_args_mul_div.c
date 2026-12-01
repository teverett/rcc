// EXPECT: 4095
// long long passing (low word at the lower address in the pushed argument too), multiply
// (the low words' product must be unsigned, so its high word comes from umul's Y) and the
// bit-serial divide/modulo, signed and unsigned.
long long pass(int x, long long y, char c) { return y + x + c; }
long long mul(long long a, long long b) { return a * b; }
long long divq(long long a, long long b) { return a / b; }
long long modq(long long a, long long b) { return a % b; }
unsigned long long udivq(unsigned long long a, unsigned long long b) { return a / b; }
unsigned long long umodq(unsigned long long a, unsigned long long b) { return a % b; }
int main() {
    int ok = 0;
    if (pass(1, 0x100000005LL, 3) == 0x100000009LL) ok += 1;
    if (mul(0x80000000LL, 2) == 0x100000000LL) ok += 2;
    if (mul(0xFFFFFFFFLL, 0xFFFFFFFFLL) == (long long)0xFFFFFFFE00000001ULL) ok += 4;
    if (mul(-3, 0x100000001LL) == -0x300000003LL) ok += 8;
    if (divq(100, 7) == 14 && modq(100, 7) == 2) ok += 16;
    if (divq(-100, 7) == -14 && modq(-100, 7) == -2) ok += 32;
    if (divq(-100000000000LL, 7) == -14285714285LL && modq(-100000000000LL, 7) == -5) ok += 64;
    if (divq(100000000000LL, -7) == -14285714285LL && modq(100000000000LL, -7) == 5) ok += 128;
    if (udivq(0xFFFFFFFFFFFFFFFFULL, 3) == 0x5555555555555555ULL) ok += 256;
    if (umodq(0xFFFFFFFFFFFFFFFFULL, 10) == 5) ok += 512;
    if (divq(0x123456789ALL, 16) == 0x123456789LL) ok += 1024;
    if (mul(0x123456789LL, 0x10) == 0x1234567890LL) ok += 2048;
    return ok;
}
