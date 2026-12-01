// EXPECT: 0
//
// A `long long` shifted left by a run-time count: ROL carries each bit through all four words.
long long shl(long long v, int n) { return v << n; }
int main() {
    int r = 0;
    if (shl(1, 40) != 0x10000000000LL) r |= 1;
    if (shl(0xFFFF, 16) != 0xFFFF0000LL) r |= 2;
    if (shl(0x8000, 33) != 0x1000000000000LL) r |= 4;
    if (shl(3, 62) != (long long)0xC000000000000000ULL) r |= 8;
    return r;
}
