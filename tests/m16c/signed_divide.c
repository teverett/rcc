// EXPECT: 42
// Signed `/` and `%` truncate toward zero; the remainder takes the dividend's sign.
int main() {
    int a = -7, b = 2;
    if (a / b != -3) return 1;
    if (a % b != -1) return 2;
    if (7 / -2 != -3) return 3;
    if (7 % -2 != 1) return 4;
    unsigned int u = 65535;
    if (u / 2 != 32767) return 5;
    return 42;
}
