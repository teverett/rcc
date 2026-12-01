// EXPECT: 15
// `x /= y` and `x %= y` with an int `x` and an unsigned int `y` divide unsigned, as `x / y`
// would: -100 / 7u is 4294967196 / 7. Covers a plain variable and an array element.
int arr[2];
int main() {
    int ok = 0;
    int x = -100;
    unsigned d = 7;
    x /= d;
    if (x == 613566742) ok += 1;
    x = -100;
    x %= d;
    if (x == 2) ok += 2;
    arr[1] = -100;
    arr[1] /= d;
    if (arr[1] == 613566742) ok += 4;
    arr[0] = -100;
    arr[0] %= 7u;
    if (arr[0] == 2) ok += 8;
    return ok;
}
