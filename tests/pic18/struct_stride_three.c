// EXPECT: 64
// Indexing an array of 3-byte structs steps 3 bytes per element (not the next power of two),
// for both the address and the values written and read back through it.
struct Three {
    char a;
    char b;
    char c;
};
int main() {
    struct Three g[3];
    char *p0 = (char *)&g[0];
    char *p2 = (char *)&g[2];
    g[1].a = 4;
    g[2].c = 7;
    return (p2 - p0) * 10 + p0[3] - p0[8] + g[2].c;
}
