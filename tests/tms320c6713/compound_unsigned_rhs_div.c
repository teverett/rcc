// EXPECT: 1
//
// `x /= y` and `x %= y` with an `unsigned int` y divide unsigned, as C's usual arithmetic
// conversions require, for a plain local, an array element and a pointer target.
int main() {
    int i = -6;
    i /= 2u;
    if (i != 2147483645) return 0;
    int a[2];
    a[1] = -6;
    a[1] /= 2u;
    if (a[1] != 2147483645) return 0;
    int j = -6;
    int *p = &j;
    *p /= 2u;
    if (j != 2147483645) return 0;
    int k = -6;
    k /= 2;
    if (k != -3) return 0;
    return 1;
}
