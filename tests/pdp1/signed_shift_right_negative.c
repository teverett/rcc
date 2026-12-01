// EXPECT: 63
// Signed >> of a negative value rounds toward minus infinity, as a two's-complement arithmetic
// shift does, and never leaves the one's-complement -0 pattern behind (-1 >> 1 must compare equal
// to -1, not to 0).
int m1 = -1;
int m5 = -5;
int m3 = -3;
int big = -131071;
int two = 2;
int main() {
    int r = 0;
    int y = m1 >> 1;
    if (y == -1) r += 1;
    if (y != 0) r += 2;
    if ((m5 >> 1) == -3) r += 4;
    if ((m3 >> two) == -1) r += 8;
    if ((big >> 1) == -65536) r += 16;
    m5 >>= two;
    if (m5 == -2) r += 32;
    return r;
}
