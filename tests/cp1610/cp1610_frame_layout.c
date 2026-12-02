// EXPECT: 321
// Parameters, locals and the saved registers share the stack; every call below writes all of
// its locals before reading its parameters back, so a local that overlapped a parameter or a
// saved register would change the result or the return path.
int mix(int a, int b, int c) {
    int x;
    int y;
    int arr[3];
    x = 100;
    y = 200;
    arr[0] = 7;
    arr[1] = 8;
    arr[2] = 9;
    return a * 100 + b * 10 + c + (x + y + arr[0] + arr[1] + arr[2]) - 324;
}

int outer(int a, int b, int c) {
    int saved;
    saved = 5;
    return mix(a, b, c) + saved - 5;
}

int main() {
    return outer(3, 2, 1);
}
