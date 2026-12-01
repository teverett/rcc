// EXPECT: 1
//
// `x /= y` with a signed int `x` and an unsigned int `y` divides unsigned (C's usual arithmetic
// conversions turn `x` into an unsigned int first), on a plain variable, an array element and
// through a pointer.
int a[3];

int main() {
    int i = -6;
    unsigned int two = 2u;
    int *p = &a[2];
    i /= two;
    if (i != 2147483645) return 0;
    a[1] = -10;
    a[1] /= 4u;
    if (a[1] != 1073741821) return 0;
    *p = -1;
    *p /= 0x80000000u;
    if (*p != 1) return 0;
    i = 100;
    i /= 7u;
    if (i != 14) return 0;
    return 1;
}
