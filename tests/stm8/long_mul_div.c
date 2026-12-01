// EXPECT: 1
// `long` multiply, divide and modulo, signed and unsigned, with C's truncation toward zero.
long a = 123456;
long b = -789;
unsigned long ua = 4000000000;
int main() {
    if (a * b != -97406784) return 0;
    if (a / b != -156 || a % b != 372) return 0;
    if (b / 10 != -78 || b % 10 != -9) return 0;
    if (ua / 3 != 1333333333UL || ua % 7 != 3) return 0;
    if (ua * 2 != 3705032704UL) return 0;
    return 1;
}
