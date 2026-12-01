// EXPECT: 15
// char/short parameters arrive as whole pushed words; on this big-endian target the value is
// in the word's last bytes, so each must be read from there (including through its address),
// signed or unsigned per its type.
int narrow(char c, short s, unsigned char u, unsigned short us) {
    return c * 1000 + s + u + us;
}
int viaaddr(char c, short s) {
    char *p = &c;
    short *q = &s;
    return *p * 100 + *q;
}
int mixed(int a, char b, int c) {
    return a + b + c;
}
int main() {
    int ok = 0;
    if (narrow(-3, 1234, 250, 60000) == -3000 + 1234 + 250 + 60000) ok += 1;
    if (viaaddr(-9, -300) == -1200) ok += 2;
    if (mixed(100000, 'A', -7) == 100000 + 65 - 7) ok += 4;
    if (narrow(127, -32768, 0, 65535) == 127000 - 32768 + 65535) ok += 8;
    return ok;
}
