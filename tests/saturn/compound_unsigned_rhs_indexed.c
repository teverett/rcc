// EXPECT: 7
//
// The same unsigned division for an array element and a target reached through a pointer, where
// the compound assignment goes through the element's address.
int a[2] = {-6, -7};
int main() {
    int r = 0;
    a[1] %= 4u;
    if (a[1] == 1) r |= 1;
    a[0] /= 2u;
    if (a[0] == 2147483645) r |= 2;
    int v = -9;
    int *p = &v;
    *p /= 3u;
    if (v == 1431655762) r |= 4;
    return r;
}
