// EXPECT: 42
// A local `long` is laid out low word first, like a global or a value read through a pointer,
// so its address can be dereferenced and passed to another function.
void store(long *p, long v) { *p = v; }
long load(long *p) { return *p; }
int main() {
    long x = 5;
    store(&x, 0x12345L);
    if (x != 0x12345L) return 1;
    long y = 0x55AA1234L;
    if (load(&y) != 0x55AA1234L) return 2;
    long *p = &y;
    if (*p != y) return 3;
    return 42;
}
