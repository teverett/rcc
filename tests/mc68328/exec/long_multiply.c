// EXPECT: 255
// 32-bit `*` on operands wider than 16 bits (the 68000's MULU.W/MULS.W only multiply 16x16), and
// struct-pointer indexing with a negative index: each check that holds sets one bit of the result.
struct T { char a; char b; char c; };
long mul(long a, long b) { return a * b; }
int main() {
    long a = 100000;
    unsigned long u = 0x10001;
    long m = -70000;
    int ok = 0;
    struct T arr[5];
    struct T *p;
    int i;
    for (i = 0; i < 5; i++) { arr[i].a = i; arr[i].c = i * 7; }
    p = &arr[4];
    if (a * 3 + 1 == 300001) ok += 1;
    if (mul(123456, 1000) == 123456000) ok += 2;
    if (u * u == 0x20001) ok += 4;
    if (m * 30000 == -2100000000) ok += 8;
    a *= 70000;
    if (a == -1589934592) ok += 16;
    if (mul(-65536, -65536) == 0) ok += 32;
    if (p[-3].a == 1 && p[-3].c == 7) ok += 64;
    i = -1;
    if (p[i].c == 21) ok += 128;
    return ok;
}
