// EXPECT: 1
// Unsigned division by a divisor with high byte 0xFF, and by a divisor above 32767 (whose
// remainder needs a 17th bit mid-division).
int main() {
    unsigned int a = 65535;
    unsigned int b = 65280;
    unsigned int c = 40000;
    return a / b == 1u && a % b == 255u && a / c == 1u && a % c == 25535u && 65534u / 65535u == 0u;
}
