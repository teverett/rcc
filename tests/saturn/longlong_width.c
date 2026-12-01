// EXPECT: 63
//
// long and long long are both 64 bits (two 32-bit chunks) on this target, so a constant above
// 32 bits keeps its exact value through arithmetic, comparison and a global initializer.
long long big = 0x123456789A;
long long neg = -0x100000001;
int main() {
    int r = 0;
    if (sizeof(long long) == 8) r |= 1;
    if (sizeof(long) == 8) r |= 2;
    long long t = 0x100000000LL;
    if (t + 5 == 0x100000005LL) r |= 4;
    if (big - 0x1200000000LL == 0x3456789ALL) r |= 8;
    if (neg + 0x100000001LL == 0) r |= 16;
    if (neg < -0x100000000LL && big > 0xFFFFFFFFLL) r |= 32;
    return r;
}
