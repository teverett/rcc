// EXPECT: 1
//
// A `long long` product needs both cross terms (lhs_lo * rhs_hi and lhs_hi * rhs_lo); the first
// must survive the multiply sequence that computes the second.
long long mul(long long a, long long b) { return a * b; }

int main() {
    if (mul(5, -3) != -15) return 0;
    if (mul(3, 0x100000000LL) != 0x300000000LL) return 0;
    if (mul(0x100000000LL, 3) != 0x300000000LL) return 0;
    if (mul(0x100000002LL, 0x300000004LL) != 0xA00000008LL) return 0;
    if (mul(123456789012LL, -3) != -370370367036LL) return 0;
    return 1;
}
