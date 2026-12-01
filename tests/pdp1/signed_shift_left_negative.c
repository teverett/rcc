// EXPECT: 31
// Signed << of a negative value doubles it, matching a two's-complement shift (-1 << 1 is -2), for
// a constant count, a variable count and a compound <<=.
int m1 = -1;
int m3 = -3;
int n = 3;
int main() {
    int r = 0;
    if ((m1 << 1) == -2) r += 1;
    if ((m3 << 2) == -12) r += 2;
    if ((m3 << n) == -24) r += 4;
    m1 <<= n;
    if (m1 == -8) r += 8;
    if ((m3 << 0) == -3) r += 16;
    return r;
}
