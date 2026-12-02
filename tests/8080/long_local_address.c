// EXPECT: 1
// A `long` local reached through a pointer - written through it, read back through it, and
// passed to another function - must use the same four bytes, low word first, as direct access.
void set(long *p, long v) { *p = v; }
long get(long *p) { return *p; }

int main() {
    long a;
    long b;
    long c;
    long *p;
    a = 7;
    b = 0;
    c = 9;
    set(&b, 0x12345678L);
    if (b != 0x12345678L) return 0;
    if (a != 7 || c != 9) return 0;
    b = 0x0BCD1234L;
    if (get(&b) != 0x0BCD1234L) return 0;
    p = &b;
    *p = 0x00450067L;
    if (b != 0x00450067L) return 0;
    if (*p != 0x00450067L) return 0;
    if (a != 7 || c != 9) return 0;
    return 1;
}
