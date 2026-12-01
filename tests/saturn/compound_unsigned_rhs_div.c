// EXPECT: 15
//
// `x /= y` and `x %= y` with a signed int `x` and an unsigned int `y` divide unsigned (C converts
// `x` to unsigned int first), for a local, a global and a char that narrows the result back.
int g = -6;
int main() {
    int r = 0;
    int i = -6;
    i /= 2u;
    if (i == 2147483645) r |= 1;
    int j = -7;
    j %= 4u;
    if (j == 1) r |= 2;
    g /= 2u;
    if (g == 2147483645) r |= 4;
    char c = -6;
    c /= 2u;
    if (c == -3) r |= 8;
    return r;
}
