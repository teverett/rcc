// EXPECT: 0
//
// A `long`/`long long` assignment's own value can be used inside a larger expression, and an
// assignment (or a call returning `long`) used as a statement leaves nothing behind on the stack,
// however many times it runs.
long a;
long b;
long long c;
long next(long v) { return v + 1; }
int main() {
    int i;
    long t;
    t = (a = 70000) + 1;
    if (t != 70001) return 1;
    if ((b = a) != 70000) return 2;
    if ((c = 0x100000000LL) != 0x100000000LL) return 3;
    for (i = 0; i < 2000; i++) {
        a = a + 1;
        next(a);
    }
    if (a != 72000) return 4;
    return 0;
}
