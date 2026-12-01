// EXPECT: 0
//
// The value of an assignment through a `long` array element or a `long *` is the stored value.
long w[2];
int main() {
    long *p = &w[1];
    long t;
    int i = 0;
    t = (w[i] = 123456) + 1;
    if (t != 123457) return 1;
    t = (*p = -5) - 1;
    if (t != -6) return 2;
    if (w[1] != -5) return 3;
    if ((w[0] = w[1]) != -5) return 4;
    return 0;
}
