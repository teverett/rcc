// EXPECT: 7
// An array of a 3-byte struct strides by 3: indexing scales by a multiply, not a shift.
struct T { char a; char b; char c; };
int main() {
    struct T l[4];
    int ok = 0;
    int i;
    char *p0 = (char *)&l[0];
    char *p3 = (char *)&l[3];
    if (p3 - p0 == 9) ok += 1;
    for (i = 0; i < 3; i++) {
        l[i].a = i;
        l[i].c = i * 10;
    }
    if (l[2].c == 20 && l[1].a == 1 && l[0].c == 0) ok += 2;
    l[2].b = 77;
    if (*(p0 + 7) == 77) ok += 4;
    return ok;
}
