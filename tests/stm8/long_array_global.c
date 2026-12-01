// EXPECT: 1
// Global `long`/`long long` arrays keep every element at its full width: initializers, indexed
// reads and indexed stores all move whole elements.
long t[3] = {100000, -2, 70000};
long long u[2] = {5000000000, -1};
int main() {
    int i = 2;
    if (t[0] + t[2] != 170000) return 0;
    if (t[1] != -2) return 0;
    t[i] = t[0] * 3;
    if (t[2] != 300000 || t[0] != 100000) return 0;
    if (u[0] != 5000000000LL || u[1] != -1) return 0;
    u[1] = u[0] + 1;
    if (u[1] != 5000000001LL) return 0;
    return 1;
}
