// EXPECT: 15
// `x /= y` and `x %= y` with an unsigned int `y` divide unsigned (C converts `x` to unsigned for
// the operation), for a plain variable, an array element and through a pointer.
int arr[2] = {-6, -7};

int main() {
    int ok = 0;
    int i = -6;
    int j = -7;
    int *p = &arr[1];
    i /= 2u;
    if (i == 2147483645) ok += 1;
    j %= 2u;
    if (j == 1) ok += 2;
    arr[0] /= 4u;
    if (arr[0] == 1073741822) ok += 4;
    *p %= 10u;
    if (*p == 9) ok += 8;
    return ok;
}
