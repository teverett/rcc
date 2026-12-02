// EXPECT: 720
// The left operand of `*` and of a comparison is held across a recursive call on the right.
int fact(int n) {
    if (1 >= n) return 1;
    return n * fact(n - 1);
}
int main() {
    if (fact(3) != 6) return 1;
    return fact(6);
}
