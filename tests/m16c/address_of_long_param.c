// EXPECT: 42
// A `long` parameter's address points at its low word.
long read(long *p) { return *p; }
long through(long v) {
    long *p = &v;
    *p = *p + 1;
    return read(&v);
}
int main() {
    if (through(0x1FFFFL) != 0x20000L) return 1;
    return 42;
}
