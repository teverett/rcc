// EXPECT: 1
//
// Multiply, divide and modulo at every width: QUOD/REMD truncate toward zero, DEID divides
// unsigned 32-bit values (including dividends and divisors with the top bit set), MEID builds
// the low 64 bits of a long long product, and the bit-serial loop divides long longs.
int sq(int a, int b) { return a / b; }
int sr(int a, int b) { return a % b; }
unsigned uq(unsigned a, unsigned b) { return a / b; }
unsigned ur(unsigned a, unsigned b) { return a % b; }
long long lq(long long a, long long b) { return a / b; }
long long lr(long long a, long long b) { return a % b; }
unsigned long long luq(unsigned long long a, unsigned long long b) { return a / b; }
unsigned long long lur(unsigned long long a, unsigned long long b) { return a % b; }

int main() {
    short s;
    unsigned char c;
    unsigned u;
    if (sq(7, 2) != 3 || sq(-7, 2) != -3 || sq(7, -2) != -3 || sq(-7, -2) != 3) return 0;
    if (sr(7, 2) != 1 || sr(-7, 2) != -1 || sr(7, -2) != 1 || sr(-7, -2) != -1) return 0;
    if (uq(4294967295U, 2U) != 2147483647U || ur(4294967295U, 2U) != 1U) return 0;
    if (uq(4000000000U, 3000000000U) != 1U || ur(4000000000U, 3000000000U) != 1000000000U) return 0;
    if (uq(5U, 4000000000U) != 0U || ur(5U, 4000000000U) != 5U) return 0;
    if (-2147483647 * 2 != 2) return 0;
    u = 65537U;
    if (u * u != 131073U) return 0;
    s = -300;
    if (s * 3 != -900 || s / 7 != -42 || s % 7 != -6) return 0;
    c = 250;
    if (c * c != 62500 || c / 3 != 83) return 0;
    if (lq(10000000000LL, 3LL) != 3333333333LL || lr(10000000000LL, 3LL) != 1LL) return 0;
    if (lq(-10000000000LL, 3LL) != -3333333333LL || lr(-10000000000LL, 3LL) != -1LL) return 0;
    if (lq(10000000000LL, -7LL) != -1428571428LL || lr(10000000000LL, -7LL) != 4LL) return 0;
    if (lq(-9LL, -2LL) != 4LL || lr(-9LL, -2LL) != -1LL) return 0;
    if (luq(18446744073709551615ULL, 10ULL) != 1844674407370955161ULL) return 0;
    if (lur(18446744073709551615ULL, 10ULL) != 5ULL) return 0;
    if (luq(18446744073709551615ULL, 9223372036854775808ULL) != 1ULL) return 0;
    if (lur(18446744073709551615ULL, 9223372036854775808ULL) != 9223372036854775807ULL) return 0;
    if (luq(12345ULL, 18446744073709551615ULL) != 0ULL) return 0;
    if (4294967295ULL * 4294967295ULL != 18446744065119617025ULL) return 0;
    if (-3000000000LL * 3LL != -9000000000LL) return 0;
    if (123456789LL * -1000LL != -123456789000LL) return 0;
    return 1;
}
