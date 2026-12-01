// EXPECT: 15
// `x /= y` and `x %= y` with an int `x` and an unsigned int `y` divide unsigned, as `x / y`
// would: with 16-bit int, -100 / 9u is 65436 / 9 = 7270 remainder 6. Covers a plain variable and
// an array element.
int arr[2];
int main() {
    int ok = 0;
    int x = -100;
    unsigned d = 9;
    x /= d;
    if (x == 7270) ok += 1;
    x = -100;
    x %= d;
    if (x == 6) ok += 2;
    arr[1] = -100;
    arr[1] /= d;
    if (arr[1] == 7270) ok += 4;
    arr[0] = -100;
    arr[0] %= 9u;
    if (arr[0] == 6) ok += 8;
    return ok;
}
