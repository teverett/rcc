// EXPECT: 31
// 64-bit multiply keeps the low 64 bits of the product, including the cross terms and the carry
// out of the low*low partial product (mulhwu).
long long mul(long long a, long long b) {
    return a * b;
}

int main() {
    int ok = 0;
    if (mul(0xFFFFFFFFLL, 0xFFFFFFFFLL) == 0xFFFFFFFE00000001LL) ok += 1;
    if (mul(0x80000000LL, 0x80000000LL) == 0x4000000000000000LL) ok += 2;
    if (mul(-3, 0x100000001LL) == -0x300000003LL) ok += 4;
    if (mul(0x123456789LL, 0x10) == 0x1234567890LL) ok += 8;
    if (mul(-1, -1) == 1) ok += 16;
    return ok;
}
