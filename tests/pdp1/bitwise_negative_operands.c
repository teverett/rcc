// EXPECT: 127
// &, | and ^ on negative signed values use their two's-complement bit patterns, as C specifies,
// although the machine stores them in one's complement.
int m1 = -1;
int m6 = -6;
int m8 = -8;
int m3 = -3;
int three = 3;
int main() {
    int r = 0;
    if ((m1 & 255) == 255) r += 1;
    if ((m6 | three) == -5) r += 2;
    if ((m6 ^ three) == -7) r += 4;
    if ((m8 & m3) == -8) r += 8;
    if ((m1 ^ m1) == 0) r += 16;
    if ((m8 | m3) == -3) r += 32;
    if ((m6 & three) == 2) r += 64;
    return r;
}
