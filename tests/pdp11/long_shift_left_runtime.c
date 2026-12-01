// EXPECT: 0
//
// A `long` shifted left by a count known only at run time loops one bit at a time with
// CLC/ROL across both words; each shift has to carry bit 15 of the low word into the high word.
long shl(long v, int n) { return v << n; }
int main() {
    int k = 3;
    long x = 1;
    int r = 0;
    if ((x << k) != 8) r |= 1;
    if (shl(0x8000, 1) != 0x10000) r |= 2;
    if (shl(0x12345, 12) != 0x12345000) r |= 4;
    if (shl(-1, 16) != -65536) r |= 8;
    if (shl(5, 0) != 5) r |= 16;
    return r;
}
