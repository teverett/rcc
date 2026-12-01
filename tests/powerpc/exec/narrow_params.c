// EXPECT: 31
// char/short parameters arrive as whole pushed words; on big-endian PowerPC the value is in the
// word's last bytes, read back with the parameter's own signedness and through its address.
int narrow(char c, short s, unsigned char u, unsigned short us) {
    return c * 1000 + s + u + us;
}
char echo(char c) {
    return c;
}
short sum2(short a, short b) {
    return a + b;
}
int viaaddr(unsigned char c, short s) {
    unsigned char *p = &c;
    short *q = &s;
    return *p + *q;
}
char table[4] = {-1, 127, -128, 5};

int main() {
    int ok = 0;
    if (narrow(-3, 1234, 250, 60000) == -3000 + 1234 + 250 + 60000) ok += 1;
    if (echo(-5) == -5 && echo(65) + 1 == 66) ok += 2;
    if (sum2(-100, 30000) == 29900) ok += 4;
    if (viaaddr(200, -7) == 193) ok += 8;
    if (echo(table[0]) == -1 && echo(table[2]) == -128 && table[3] == 5) ok += 16;
    return ok;
}
