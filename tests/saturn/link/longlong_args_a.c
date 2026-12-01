// EXPECT: 7
//
// 64-bit arguments and return values crossing an object boundary keep both 32-bit halves.
long long combine(long long hi, int lo, long long bias);
extern long long total;
int main() {
    int r = 0;
    if (combine(0x500000000LL, 7, 0x100000000LL) == 0x600000007LL) r |= 1;
    if (total == 0x600000007LL) r |= 2;
    if (combine(-0x100000000LL, -1, 0) == -0x100000001LL) r |= 4;
    return r;
}
