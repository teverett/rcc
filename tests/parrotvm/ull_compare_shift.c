// EXPECT: 1
// unsigned long long comparisons are unsigned and >> shifts in zero bits.
unsigned long long idu(unsigned long long v) { return v; }

int main() {
    unsigned long long h = idu(0x8000000000000000ULL);
    unsigned long long one = idu(1ULL);
    int n = 63;
    if (!(h > one)) return 0;
    if (h < one) return 0;
    if (!(one <= h)) return 0;
    if (!(h >= one)) return 0;
    if (h >> n != 1ULL) return 0;
    if (h >> 4 != 0x0800000000000000ULL) return 0;
    if (h >> 0 != h) return 0;
    if ((idu(0) - one) >> 60 != 15ULL) return 0;
    return 1;
}
