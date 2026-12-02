// EXPECT: 1
// Reading a `long` local through its address, and through a pointer to one element of a
// pair of `long long` locals, sees the value a direct access stored.
long get(long *p) { return *p; }
long long get_ll(long long *p) { return *p; }

int main() {
    long a;
    long long q;
    int *w;
    a = 0x00030002L;
    if (get(&a) != 0x00030002L) return 0;
    w = (int *)&a;
    if (w[0] != 2 || w[1] != 3) return 0;
    q = 0x0004000300020001LL;
    if (get_ll(&q) != 0x0004000300020001LL) return 0;
    return 1;
}
