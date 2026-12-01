// EXPECT: 1
// Unsigned division by zero finishes (the long division runs a fixed 16 steps) with quotient
// 0xFFFF and remainder equal to the dividend, rather than looping forever.
int main() {
    unsigned int a = 1234;
    unsigned int z = 0;
    return (a / z == 65535u) && (a % z == 1234);
}
