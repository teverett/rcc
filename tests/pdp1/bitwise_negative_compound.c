// EXPECT: 15
// Compound &=, |= and ^= on negative signed values use two's-complement bit patterns too.
int a = -1;
int b = -6;
int c = -6;
int d = 5;
int main() {
    int r = 0;
    a &= 0x0F0;
    if (a == 240) r += 1;
    b |= 3;
    if (b == -5) r += 2;
    c ^= 3;
    if (c == -7) r += 4;
    d ^= -1;
    if (d == -6) r += 8;
    return r;
}
