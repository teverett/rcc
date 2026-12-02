// EXPECT: 1
// A `long long` local reached through a pointer must use the same eight bytes, low word first,
// as direct access, without touching its neighbours.
void set(long long *p, long long v) { *p = v; }
long long get(long long *p) { return *p; }

int main() {
    long long a;
    long long b;
    long long c;
    a = 7;
    b = 0;
    c = 9;
    set(&b, 0x123456789ABCLL);
    if (b != 0x123456789ABCLL) return 0;
    if (a != 7 || c != 9) return 0;
    b = 0x0102030405060708LL;
    if (get(&b) != 0x0102030405060708LL) return 0;
    if (get(&a) != 7) return 0;
    if (get(&c) != 9) return 0;
    return 1;
}
