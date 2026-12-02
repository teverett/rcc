// EXPECT: 1
// A store through the address of a `long` local must land in that local's own four bytes,
// low word first, without touching its neighbours.
void set(long *p, long v) { *p = v; }
long make() { return 0x32000L; }
void set_call(long *p) { *p = make(); }

int main() {
    long a;
    long b;
    long c;
    a = 7;
    b = 0;
    c = 9;
    set(&b, 0x12345678L);
    if (b != 0x12345678L) return 0;
    if (a != 7 || c != 9) return 0;
    set_call(&b);
    if (b != 0x32000L) return 0;
    if (a != 7 || c != 9) return 0;
    return 1;
}
