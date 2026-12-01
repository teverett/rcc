// EXPECT: 15
// long long locals interleaved with int and char locals each keep their own storage: writing
// one never changes a neighbour, the caller's locals, or the frame's saved registers (the first
// local here is a long long, which sits directly below the saved frame pointer).
int mix(int seed) {
    long long a;
    char c = 7;
    int i = 11;
    long long b;
    int ok = 0;
    a = -1;
    b = 0x123456789LL;
    i = i + seed;
    if (a == -1 && b == 0x123456789LL) ok += 1;
    if (i == 11 + seed && c == 7) ok += 2;
    a = b + a;
    if (a == 0x123456788LL && i == 11 + seed) ok += 4;
    return ok;
}
int main() {
    int before = 1000;
    int r = mix(4);
    return r + (r == 7 && before == 1000) * 8;
}
