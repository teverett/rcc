// EXPECT: 1
// Multiply/divide/modulo at every width, including long long (exercises genMulCore/
// genDivModCore's bit-serial loops and their wide, word-chunked counterparts).
long long llmul(long long a, long long b) { return a * b; }

int main() {
    int a = 1234, b = -7;
    unsigned int ua = 60000, ub = 7;
    long la = 100000L, lb = -3L;
    unsigned long ula = 3000000000UL, ulb = 7UL;
    long long lla = 5000000000LL, llb = 3LL;

    if (a * b != -8638) return 0;
    if (a / b != -176) return 0;
    if (a % b != 2) return 0;
    if (ua / ub != 8571) return 0;
    if (ua % ub != 3) return 0;
    if (la * lb != -300000L) return 0;
    if (la / lb != -33333L) return 0;
    if (la % lb != 1L) return 0;
    if (ula / ulb != 428571428UL) return 0;
    if (ula % ulb != 4UL) return 0;
    if (llmul(lla, llb) != 15000000000LL) return 0;
    if (lla / llb != 1666666666LL) return 0;
    if (lla % llb != 2LL) return 0;

    return 1;
}
