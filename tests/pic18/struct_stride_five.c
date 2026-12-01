// EXPECT: 10
// A 5-byte struct array element sits 5 bytes after the previous one.
struct Five {
    char a;
    char b;
    char c;
    char d;
    char e;
};
int main() {
    struct Five g[3];
    char *p0 = (char *)&g[0];
    char *p2 = (char *)&g[2];
    return p2 - p0;
}
