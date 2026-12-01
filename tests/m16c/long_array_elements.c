// EXPECT: 42
// `long` and `long long` array elements are read and written in full.
long g[3];
long long gg[2];
int main() {
    g[0] = 100000L;
    g[2] = -3L;
    gg[1] = 0x100000002LL;
    if (g[0] != 100000L) return 1;
    if (g[2] != -3L) return 2;
    if (gg[1] != 0x100000002LL) return 3;
    if ((int)(gg[1] >> 32) != 1) return 4;
    return 42;
}
