// `long` and `long long` multiply, divide and modulo for every sign combination, truncating toward
// zero, plus unsigned values with the top bit set: one point per check.
// EXPECT: 10
long a = 1000003;
long b = -977;
unsigned long ua = 4026531840;
long long big = 123456789012;

int main() {
    int ok = 0;
    ok = ok + (a * b == -977002931);
    ok = ok + (a / b == -1023);
    ok = ok + (a % b == 532);
    ok = ok + (-a / b == 1023);
    ok = ok + (-a % b == -532);
    ok = ok + (ua / 16 == 0x0F000000UL);
    ok = ok + (ua % 7 == 4026531840UL % 7);
    ok = ok + (big * -3 == -370370367036LL);
    ok = ok + (big / -1000 == -123456789LL);
    ok = ok + (big % 1000 == 12);
    return ok;
}
