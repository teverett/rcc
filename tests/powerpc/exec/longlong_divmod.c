// EXPECT: 255
// 64-bit division and remainder need all 64 quotient bits: large dividends, quotients above 2^32,
// negative operands rounding toward zero, and unsigned values with the top bit set.
long long q(long long a, long long b) {
    return a / b;
}
long long m(long long a, long long b) {
    return a % b;
}
unsigned long long uq(unsigned long long a, unsigned long long b) {
    return a / b;
}
unsigned long long um(unsigned long long a, unsigned long long b) {
    return a % b;
}

int main() {
    int ok = 0;
    if (q(0x123456789ALL, 16) == 0x123456789LL) ok += 1;
    if (q(0x7FFFFFFFFFFFFFFFLL, 3) == 0x2AAAAAAAAAAAAAAALL) ok += 2;
    if (q(-1000000000007LL, 1000) == -1000000000LL) ok += 4;
    if (m(-1000000000007LL, 1000) == -7) ok += 8;
    if (q(7, -2) == -3 && m(7, -2) == 1) ok += 16;
    if (uq(0xFFFFFFFFFFFFFFFFULL, 3) == 0x5555555555555555ULL) ok += 32;
    if (um(0xFFFFFFFFFFFFFFFFULL, 10) == 5) ok += 64;
    if (q(0x100000000LL, 0x100000000LL) == 1 && m(0x300000001LL, 0x100000000LL) == 1) ok += 128;
    return ok;
}
