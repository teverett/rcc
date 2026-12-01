// A char global occupies one byte: a store through a char pointer and a direct read of the
// global must agree, and the neighbouring global is left untouched.
// EXPECT: 5
char g = -1;
char h = 7;

int main() {
    char *p = &g;
    *p = 5;
    if (h != 7) return 100;
    return g;
}
