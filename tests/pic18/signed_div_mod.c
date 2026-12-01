// EXPECT: 2967
// Signed `/` and `%` truncate toward zero (C99 6.5.5): -7 / 2 == -3, -7 % 2 == -1,
// -32767 / -10 == 3276, and a remainder takes the dividend's sign.
int main() {
    int a = -7;
    int b = 2;
    int c = -32767;
    int d = -10;
    return a / b * 100 + a % b * 10 + c / d + (7 % -2 == 1);
}
