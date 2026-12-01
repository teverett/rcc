// EXPECT: 0
//
// `int` is 16 bits: arithmetic wraps at 2^16, unsigned values above 32767 compare, divide and
// shift as unsigned, signed division truncates toward zero (remainder takes the dividend's
// sign), and shifts/bitwise operators on negative values are two's complement.
int main() {
    int a = 32767; unsigned u = 65535; unsigned v = 40000; int n = -7; int d = 2; int m = -2;
    int r = 0;
    a = a + 1; if (a != -32768) r |= 1;
    u = u + 1; if (u != 0) r |= 2;
    if (!(v > 30000u)) r |= 4;
    if (v < 1u) r |= 8;
    if (v / 3 != 13333) r |= 16;
    if (v % 7 != 2) r |= 32;
    if ((v >> 1) != 20000) r |= 64;
    if (n / d != -3) r |= 128;
    if (n % d != -1) r |= 256;
    if (7 / m != -3) r |= 512;
    if (7 % m != 1) r |= 1024;
    if ((n >> 1) != -4) r |= 2048;
    if ((n & 0xFF) != 249) r |= 4096;
    if ((n << 2) != -28) r |= 8192;
    if ((n ^ 5) != -4) r |= 16384;
    return r;
}
