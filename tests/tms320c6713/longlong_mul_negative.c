// EXPECT: 1
//
// `long long` multiplies with negative operands on either side, through locals rather than
// call arguments.
int main() {
    long long a = -7;
    long long b = 1000000007;
    long long c = a * b;
    if (c != -7000000049LL) return 0;
    c = b * a;
    if (c != -7000000049LL) return 0;
    a = -4294967296LL;
    b = -3;
    if (a * b != 12884901888LL) return 0;
    a = -1;
    if (a * a != 1) return 0;
    return 1;
}
