// EXPECT: 42
// `long` <-> `long long`: widening sign/zero-fills the new high words; narrowing keeps the low
// words.
int main() {
    long a = -70000L;
    long long w = a;
    if ((int)(w >> 48) != -1) return 1;
    if (w != -70000LL) return 2;
    unsigned long ua = 0x80000000UL;
    unsigned long long uw = ua;
    if ((int)(uw >> 32) != 0) return 3;
    long long big = 0x123456789ALL;
    long low = (long)big;
    if (low != 0x3456789AL) return 4;
    return 42;
}
