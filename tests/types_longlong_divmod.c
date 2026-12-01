// EXPECT: 1
//
// `long long` divide/modulo - the one operation with no 32-bit x86
// hardware instruction wide enough, so this is synthesized as a bit-
// serial long division (genWideDivMod). Checks unsigned division/
// modulo, then signed division/modulo with every combination of
// operand signs, since the signed path negates magnitudes going in
// and fixes the quotient/remainder's sign coming out (quotient
// negative iff signs differ; remainder takes the dividend's own
// sign, same as plain `int` division already does).
int main() {
    unsigned long long ua;
    unsigned long long ub;
    ua = 10000000000ULL;   // > UINT_MAX, needs a real 64-bit divisor path
    ub = 3ULL;
    if (ua / ub != 3333333333ULL) return 0;
    if (ua % ub != 1ULL) return 0;

    long long a;
    long long b;
    a = 7LL;
    b = 2LL;
    if (a / b != 3LL) return 0;      // + / + = +
    if (a % b != 1LL) return 0;

    a = -7LL;
    b = 2LL;
    if (a / b != -3LL) return 0;      // - / + = - (truncated toward zero)
    if (a % b != -1LL) return 0;       // remainder takes dividend's sign

    a = 7LL;
    b = -2LL;
    if (a / b != -3LL) return 0;       // + / - = -
    if (a % b != 1LL) return 0;

    a = -7LL;
    b = -2LL;
    if (a / b != 3LL) return 0;         // - / - = +
    if (a % b != -1LL) return 0;

    a = 10000000000LL;
    b = 3LL;
    if (a / b != 3333333333LL) return 0;

    return 1;
}
