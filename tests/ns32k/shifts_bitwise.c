// EXPECT: 1
//
// Shifts by constant and variable counts through ASHD (signed) and LSHD (unsigned) with a negated
// count for a right shift, the rotate idiom, the bitwise operators, compound assignment, and
// long long shifts across the word boundary.
unsigned rotl(unsigned v, int n) { return (v << n) | (v >> (32 - n)); }

int main() {
    int i;
    int n;
    unsigned u;
    long long w;
    unsigned long long uw;
    n = 4;
    i = -256;
    if (i >> n != -16) return 0;
    if (i >> 4 != -16) return 0;
    u = 0x80000000U;
    if (u >> n != 0x08000000U) return 0;
    if (u >> 31 != 1U) return 0;
    if (1 << 31 >= 0) return 0;
    if ((3 << n) != 48) return 0;
    if (rotl(0x80000001U, 1) != 3U) return 0;
    if (rotl(0x12345678U, 8) != 0x34567812U) return 0;
    if ((0xF0F0 & 0x0FF0) != 0x00F0 || (0xF000 | 0x000F) != 0xF00F || (0xFF00 ^ 0x0FF0) != 0xF0F0) return 0;
    if (~0 != -1) return 0;
    i = 0x55;
    i &= 0x0F;
    i |= 0x30;
    i ^= 0x01;
    i <<= 2;
    i >>= 1;
    if (i != 0x68) return 0;
    u = 0xFFFFFFFFU;
    u >>= n;
    if (u != 0x0FFFFFFFU) return 0;
    w = 1LL;
    w = w << 40;
    if (w != 1099511627776LL) return 0;
    n = 33;
    w = -1099511627776LL;
    if ((w >> n) != -128LL) return 0;
    uw = 0x8000000000000000ULL;
    if ((uw >> 63) != 1ULL || (uw >> n) != 0x40000000ULL) return 0;
    uw = 0x00000001FFFFFFFFULL;
    if ((uw << 4) != 0x0000001FFFFFFFF0ULL) return 0;
    if ((uw & 0x100000001ULL) != 0x100000001ULL || (uw ^ uw) != 0ULL || (uw | 0ULL) != uw) return 0;
    if (~0ULL != 18446744073709551615ULL) return 0;
    n = 0;
    if ((uw << n) != uw) return 0;
    return 1;
}
