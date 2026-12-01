// EXPECT: 255
// long long multiply needs an unsigned low-word partial product (bit 31 of a low word set),
// and long long divide/modulo needs all 64 dividend bits; operands passed and returned through
// calls keep their word order.
long long mul(long long a, long long b) {
    return a * b;
}
long long quot(long long a, long long b) {
    return a / b;
}
long long rem(long long a, long long b) {
    return a % b;
}

int main() {
    int ok = 0;
    long long big = 0x80000000LL;
    unsigned long long u = 0xFFFFFFFFFFFFFFFFULL;
    if (mul(0xFFFFFFFFLL, 1) == 0xFFFFFFFFLL) ok += 1;
    if (big * big == 0x4000000000000000LL) ok += 2;
    if (mul(-3, 0x100000001LL) == -0x300000003LL) ok += 4;
    if (quot(0x123456789ALL, 16) == 0x123456789LL) ok += 8;
    if (rem(-1000000000007LL, 1000) == -7) ok += 16;
    if (u / 3 == 0x5555555555555555ULL) ok += 32;
    if (quot(-0x200000000LL, 2) == -0x100000000LL) ok += 64;
    if (u % 10 == 5) ok += 128;
    return ok;
}
