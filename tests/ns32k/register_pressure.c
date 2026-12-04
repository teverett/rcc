// EXPECT: 1
//
// Deeply nested expressions: every pending operand is spilled to the stack (TOS) around the
// nested evaluation, so register pressure never runs out; also mixed int/long long trees and
// comparisons used as values (Scond).
int a = 3;
int b = 5;
int c = 7;

int main() {
    long long w;
    unsigned long long big;
    unsigned long long one;
    int r;
    r = ((a + b) * (c - a)) - ((b * c) / (a + 1)) + ((a * a * a) % (b + 2)) - ((c << 2) >> 1);
    if (r != 32 - 8 + 6 - 14) return 0;
    r = (a < b) + (b < a) * 2 + (a == 3) * 4 + (c >= 7) * 8 + (c > 7) * 16 + (a != b) * 32 + (b <= 5) * 64;
    if (r != 1 + 4 + 8 + 32 + 64) return 0;
    r = (-1 < 1) + ((unsigned)-1 < 1U) * 2 + (3000000000U > 2U) * 4;
    if (r != 1 + 4) return 0;
    w = ((long long)a * 1000000000LL + b) * ((long long)c - 6LL) - (long long)(a + b + c);
    if (w != 3000000005LL - 15LL) return 0;
    r = a + (b + (c + (a + (b + (c + (a + (b + (c + (a + (b + c))))))))));
    if (r != 4 * (3 + 5 + 7)) return 0;
    w = -1LL;
    if (!(w < 0LL) || !(w < 1LL) || (w > 0LL) || !(4294967296LL > 4294967295LL)) return 0;
    big = 18446744073709551615ULL;
    one = 1ULL;
    if (!(big > one) || (big < one) || !(big >= big) || !(4294967296ULL > 4294967295ULL)) return 0;
    if (!(-4294967296LL < -4294967295LL) || (5LL != 5LL) || !(5LL <= 5LL) || !(5LL >= 5LL)) return 0;
    return 1;
}
