// EXPECT: 9
// A local array initialized with addresses holds those addresses, the first element included.
int x = 4;
int y = 5;
int f() { return 0; }

int main() {
    int t[3] = {x, y, f};
    int *p = t[0];
    int *q = t[1];
    return *p + *q;
}
