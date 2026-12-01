// EXPECT: 42
// Indexing a local array of 3- and 5-byte structs scales by the struct's real size.
struct Three { char a; char b; char c; };
struct Five { char a; char b; char c; char d; char e; };
int main() {
    struct Three t[4];
    struct Five f[3];
    if ((char *)&t[3] - (char *)&t[0] != 9) return 1;
    if ((char *)&f[2] - (char *)&f[0] != 10) return 2;
    int i = 2;
    t[i].b = 7;
    f[i].e = 99;
    if (t[2].b != 7) return 3;
    if (f[2].e != 99) return 4;
    return 42;
}
