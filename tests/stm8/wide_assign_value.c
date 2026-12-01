// EXPECT: 1
// A `long`/`long long` assignment is itself an expression with the assigned value: chained,
// array-element and pointer assignments leave that value for the enclosing expression and keep
// the hardware stack balanced.
long a;
long b;
long arr[2];
long long q;
int main() {
    long *p = &b;
    int i;
    a = b = 70000;
    if (a != 70000 || b != 70000) return 0;
    if ((arr[1] = 123456) != 123456 || arr[1] != 123456) return 0;
    if ((*p = -5) + 1 != -4 || b != -5) return 0;
    for (i = 0; i < 500; i++) q = a = 99999;
    if (q != 99999) return 0;
    return 1;
}
