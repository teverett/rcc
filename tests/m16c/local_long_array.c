// EXPECT: 42
// A local `long` array indexed by a variable.
int main() {
    long a[4];
    int i;
    long step = 0;
    for (i = 0; i < 4; i++) {
        a[i] = step;
        step = step + 70000L;
    }
    long s = 0;
    for (i = 0; i < 4; i++) s = s + a[i];
    if (s != 420000L) return 1;
    return 42;
}
