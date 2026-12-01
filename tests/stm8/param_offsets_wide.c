// EXPECT: 1
// A `long` parameter between narrow ones occupies two words with its most significant word
// first, and the callee pops exactly its own argument bytes, so repeated and recursive calls with
// mixed-width parameters keep the frame stack balanced.
long sum3(int a, long b, int c) { return a + b + c; }
long depth(long acc, int n) {
    if (n == 0) return acc;
    return depth(acc + 70000, n - 1);
}
int main() {
    int i;
    for (i = 0; i < 50; i++) {
        if (sum3(1, 100000, 2) != 100003) return 0;
    }
    if (depth(5, 4) != 280005) return 0;
    if (sum3(-1, -100000, -2) != -100003) return 0;
    return 1;
}
