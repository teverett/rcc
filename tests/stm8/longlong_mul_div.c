// EXPECT: 1
// `long long` multiply, divide and modulo across a call, including negative operands.
long long mul(long long x, long long y) { return x * y; }
long long quo(long long x, long long y) { return x / y; }
long long rem(long long x, long long y) { return x % y; }
int main() {
    if (mul(123456789LL, -1000LL) != -123456789000LL) return 0;
    if (quo(-123456789000LL, 1000LL) != -123456789LL) return 0;
    if (rem(-123456789123LL, 1000LL) != -123LL) return 0;
    if (quo(9000000000000000000LL, 3LL) != 3000000000000000000LL) return 0;
    if (rem(9000000000000000001LL, 7LL) != 3LL) return 0;
    return 1;
}
