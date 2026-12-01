// EXPECT: 1
//
// `x %= y` with a signed int `x` and an unsigned int `y` takes the unsigned remainder (C's usual
// arithmetic conversions turn `x` into an unsigned int first), on a plain variable, an array
// element and through a pointer.
int a[3];

int main() {
    int i = -6;
    unsigned int seven = 7u;
    int *p = &a[0];
    i %= seven;
    if (i != 5) return 0;          // 4294967290 % 7
    a[2] = -1;
    a[2] %= 10u;
    if (a[2] != 5) return 0;       // 4294967295 % 10
    *p = -100;
    *p %= 0x80000001u;
    if (*p != 2147483547) return 0; // 4294967196 - 2147483649
    i = -7;
    i %= 3;
    if (i != -1) return 0;         // a signed divisor still truncates toward zero
    return 1;
}
