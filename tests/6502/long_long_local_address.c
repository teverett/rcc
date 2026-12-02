// EXPECT: 1
// A `long long` local reached through its address uses the same eight bytes, low byte first,
// as direct access, and a store through that address leaves its neighbours alone.
void set(long long *p, long long v) { *p = v; }
long long get(long long *p) { return *p; }

int main() {
    long long a;
    long long b;
    long long c;
    char *bytes;
    a = 7;
    b = 0;
    c = 9;
    set(&b, 0x0102030405060708LL);
    if (b != 0x0102030405060708LL) return 0;
    if (get(&a) != 7 || get(&c) != 9) return 0;
    bytes = (char *)&b;
    if (bytes[0] != 8 || bytes[3] != 5 || bytes[7] != 1) return 0;
    bytes[7] = 0x20;
    if (get(&b) != 0x2002030405060708LL) return 0;
    return 1;
}
