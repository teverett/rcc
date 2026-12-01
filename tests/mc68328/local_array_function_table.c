// EXPECT: 4321
// A local array initialized with function names holds their addresses: calling through each
// element runs that function.
int one() { return 1; }
int two() { return 2; }
int three() { return 3; }
int four() { return 4; }
int main() {
    int ops[4] = { four, three, two, one };
    int i;
    int r = 0;
    for (i = 0; i < 4; i++) r = r * 10 + (ops[i])();
    return r;
}
