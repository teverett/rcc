// K has no preprocessor/extern and no I/O of any kind (see
// docs/k-language.md) - this example exercises generics, a plain
// class, array indexing, and recursion (K has no loop statement), and
// hands the result back as main()'s own return value instead of
// printing it - see test.py for how that value is actually observed.

class Box<T> {
    T value;
    T get() { return this.value; }
    void set(T v) { this.value = v; }
};

class Vec2 {
    int32 x;
    int32 y;
    int32 sum() { return this.x + this.y; }
};

int32 factorial(int32 n) {
    if (n <= 1) { return 1; }
    return n * factorial(n - 1);
}

int32 main() {
    Box<int32> b;
    b.set(6);

    Vec2 v;
    v.x = 3;
    v.y = 4;

    int32 arr[3];
    arr[0] = 1;
    arr[1] = 2;
    arr[2] = 3;

    return b.get() + v.sum() + arr[0] + arr[1] + arr[2] + factorial(4);
}
