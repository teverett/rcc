// EXPECT: 1
// A `long` operation whose right operand is itself a `long` operation: the left operand's
// value has to survive the right operand's evaluation.
long r;
long a = 100000;
long b = 3;

int main() {
    r = 300000;
    if (!(r == 150000 + 150000)) return 0;
    if ((a + b) - (a - b) != 6) return 0;
    if ((a + b) * (b - 1) != 200006) return 0;
    if ((a * b) + (a / b) != 333333) return 0;
    if ((a | b) - (a & b) != (a ^ b)) return 0;
    if ((a << 2) < (a + a)) return 0;
    return 1;
}
