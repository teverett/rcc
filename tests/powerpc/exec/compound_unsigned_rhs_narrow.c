// EXPECT: 7
// A narrow `x` with an unsigned int `y` in `x /= y` / `x %= y`: C divides unsigned in 32 bits and
// truncates the result back to `x`'s width.
int main() {
    int ok = 0;
    char c = -6;
    short s = -8;
    int k = 100;
    c /= 2u;
    if (c == -3) ok += 1;
    s %= 3u;
    if (s == 2) ok += 2;
    k /= 7u;
    if (k == 14) ok += 4;
    return ok;
}
