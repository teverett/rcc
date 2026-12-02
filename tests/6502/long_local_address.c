// EXPECT: 1
// A `long` local reached through its address uses the same four bytes, low byte first, as
// direct access, and a store through that address leaves its neighbours alone.
void set(long *p, long v) { *p = v; }
long get(long *p) { return *p; }

int main() {
    long a;
    long b;
    long c;
    char *bytes;
    a = 7;
    b = 0;
    c = 9;
    set(&b, 0x12345678L);
    if (b != 0x12345678L) return 0;
    if (a != 7 || c != 9) return 0;
    bytes = (char *)&b;
    if (bytes[0] != 0x78 || bytes[1] != 0x56 || bytes[2] != 0x34 || bytes[3] != 0x12) return 0;
    bytes[0] = 0x11;
    if (get(&b) != 0x12345611L) return 0;
    return 1;
}
