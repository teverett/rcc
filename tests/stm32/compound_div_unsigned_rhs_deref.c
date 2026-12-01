// EXPECT: 7
// `*p /= y` and `*p %= y` through a pointer, with an int target and an unsigned int `y`, divide
// unsigned as `*p / y` would: -9 / 4u is 4294967287 / 4 = 1073741821, remainder 3.
int main() {
    int ok = 0;
    int v = -9;
    int *p = &v;
    unsigned d = 4;
    *p /= d;
    if (v == 1073741821) ok += 1;
    v = -9;
    *p %= d;
    if (v == 3) ok += 2;
    v = -9;
    *p /= 3;
    if (v == -3) ok += 4;
    return ok;
}
