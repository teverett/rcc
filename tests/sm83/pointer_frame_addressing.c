// EXPECT: 1
// Several locals of different widths plus a local array, read and written through pointers
// taken into the middle of the frame - exercises loadFrameAddr()'s own offset arithmetic (see
// SM83Codegen.cpp) across Param/Local, scalar/array and narrow/wide slots in one function.
int addOne(int *p) {
    *p = *p + 1;
    return *p;
}

int sumArray(int *arr, int n) {
    int i;
    int total;
    total = 0;
    for (i = 0; i < n; i++) total = total + arr[i];
    return total;
}

int main(void) {
    char c;
    int x;
    long w;
    int arr[4];
    int i;
    int ok;

    c = 5;
    x = 10;
    w = 1000000;
    for (i = 0; i < 4; i++) arr[i] = i * 3;

    ok = 1;
    ok = ok && (addOne(&x) == 11);
    ok = ok && (sumArray(&arr[0], 4) == 0 + 3 + 6 + 9);
    ok = ok && (c == 5);
    ok = ok && (w == 1000000);
    ok = ok && (w % 100 == 0);
    return ok;
}
