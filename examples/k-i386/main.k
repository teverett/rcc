// K has no preprocessor/extern and no I/O of any kind, and is fully OO
// (see docs/k-language.md): there's nothing at top level besides a
// class, so 'Application's own 'main' method is the program's entry
// point. This example exercises generics, a plain class with field
// defaults (every scalar field needs an initializer, which doubles as
// its default value whenever an instance is declared), a static array
// initializer, 'foreach' (K's only loop - see docs/k-language.md's
// "foreach" - everything else still has to be written as recursion),
// an unqualified call inside a method (sugar for 'this.method(...)'),
// recursion, and an inline 'asm { }' block (i386-specific by
// construction, same as C's own - see "Inline asm" - here just a real
// no-op, executed without disturbing anything around it), and hands
// the result back as 'main()'s own return value instead of printing
// it - see test.py for how that value is actually observed.

class Box<T> {
    T value = 0;
    T get() { return this.value; }
    void set(T v) { this.value = v; }
};

class Vec2 {
    int32 x = 0;
    int32 y = 0;
    int32 sum() { return this.x + this.y; }
};

class Application {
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

        int32 arr[3] = [1, 2, 3];
        int32 arrSum = 0;
        foreach (int32 e : arr) { arrSum = arrSum + e; }

        asm { mov eax, eax }

        return b.get() + v.sum() + arrSum + factorial(4);
    }
};
