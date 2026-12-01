// EXPECT: 0
//
// A `long` array element is read and written as both of its words, through a constant and a
// variable index, and an element's address works as a `long *`.
long w[3];
int main() {
    int i = 1;
    int r = 0;
    long *p;
    w[0] = 100000;
    w[i] = -200000;
    w[2] = 65536;
    if (w[0] != 100000) r |= 1;
    if (w[i] != -200000) r |= 2;
    if (w[2] != 65536) r |= 4;
    if (w[i] + w[0] != -100000) r |= 8;
    w[i] = w[i] + 5;
    if (w[1] != -199995) r |= 16;
    p = &w[2];
    *p = *p + 1;
    if (w[2] != 65537) r |= 32;
    w[i + 1] = w[i] - w[0];
    if (w[2] != -299995) r |= 64;
    return r;
}
