// EXPECT: 63
//
// 64-bit shifts (the runtime's __shl64/__shr64/__sar64) across the 32-bit halves: a signed
// right shift copies the sign bit, an unsigned one shifts in zeros, and the count may itself be
// a 64-bit value.
int main() {
    int r = 0;
    long long x = 1;
    if ((x << 40) == 0x10000000000LL) r |= 1;
    long long n = -0x10000000000LL;
    if ((n >> 8) == -0x100000000LL) r |= 2;
    unsigned long long u = 0x8000000000000000ULL;
    if ((u >> 63) == 1 && (u >> 32) == 0x80000000ULL) r |= 4;
    if ((x << 63) < 0) r |= 8;
    long long count = 36;
    if ((0x123456789ALL >> count) == 1) r |= 16;
    long long m = -1;
    if ((m >> 63) == -1 && (m << 0) == -1) r |= 32;
    return r;
}
