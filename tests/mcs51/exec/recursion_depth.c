// Nine levels of recursion with an expression temporary live across each call: return
// addresses, saved frame pointers and temporaries all fit the hardware stack, which starts above
// the pseudo-registers instead of overwriting them.
// EXPECT: 45
int sum(int n) {
    if (n == 0) return 0;
    return n + sum(n - 1);
}

int main() {
    return sum(9);
}
