// EXPECT: 1234
// A `long` parameter is stored least significant word first, so reading it through a pointer
// to the parameter sees the same value as reading the parameter directly.
long through_pointer(long v, int bias) {
    long *p;
    p = &v;
    return *p + bias;
}

int main() {
    long r;
    r = through_pointer(70000L, 4);
    if (r != 70004L) return 1;
    r = through_pointer(-5L, 0);
    if (r != -5L) return 2;
    return 1234;
}
