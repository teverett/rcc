// EXPECT: 3
// A function whose only local is a long long: both of its words stay inside the function's
// own locals area, below the saved frame pointer and return address, so returning still works.
long long only(int v) {
    long long b;
    b = v;
    b = b * 3;
    return b;
}
int main() {
    int ok = 0;
    if (only(-5) == -15) ok += 1;
    if (only(100000) == 300000) ok += 2;
    return ok;
}
