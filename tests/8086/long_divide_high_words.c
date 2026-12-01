// EXPECT: 1
// `long` division and remainder whose quotient or remainder needs the high word.
int main() {
    unsigned long a = 4000000000UL;
    unsigned long q = a / 3;
    if (q != 1333333333UL) return 0;
    if (a % 3000000000UL != 1000000000UL) return 0;
    long s = -2000000000L;
    if (s / 7 != -285714285L) return 0;
    if (s % 300000 != -200000L) return 0;
    if (0x12345678L / 0x10 != 0x1234567L) return 0;
    return 1;
}
