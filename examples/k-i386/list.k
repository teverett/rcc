// A fixed-capacity generic list - K has no heap/dynamic allocation
// (see docs/k-language.md), so List<T>'s backing storage is just an
// ordinary class field array (a declarator's '[' size ']' always needs
// a compile-time-constant size), grown by an explicit length counter
// rather than ever resized. sum() recurses instead of looping (K has
// no loop statement) - each step is a method call on 'this', the one
// receiver shape a method call can always take.
//
// Like string.k, this is its own standalone program (its own
// 'Application', K being fully OO), not something main.k links
// against: KFrontend.cpp scopes a file's classes to that file alone.
// Each distinct instantiation (List<int32>, List<int8>, ...) is
// monomorphized onto its own struct and methods - see KFrontend.cpp's
// own header comment - so List<int32>'s push/get/sum and List<int8>'s
// are genuinely separate generated functions, not one shared by a
// runtime tag check.
//
// sum()'s own return type is T, so this class can only be instantiated
// with a scalar T: rcc's IR has no by-value struct calling convention,
// and a method (same as a free function) can't return a class type -
// see docs/k-language.md's "Classes and generics". A List<T> without
// sum() wouldn't have that restriction.
//
// K has no constructors, but every scalar field - including a scalar
// *array* field, like 'items' here - needs an initializer of its own
// (see docs/k-language.md's "Scope: in"/"Class field defaults"),
// which doubles as its default value whenever a local of this class
// is declared. 'len's own '= 0' is exactly what used to have to be
// written by hand at every call site (`ints.len = 0;`) before that
// rule existed; skipping it used to mean push() wrote through a
// garbage index, reading len out of uninitialized stack memory.

class List<T> {
    T items[8] = [0*];
    int32 len = 0;

    int32 length() { return this.len; }
    T get(int32 i) { return this.items[i]; }
    void set(int32 i, T v) { this.items[i] = v; }

    void push(T v) {
        this.items[this.len] = v;
        this.len = this.len + 1;
    }

    // Recursive sum of elements from index i to length()-1.
    T sumFrom(int32 i) {
        if (i >= this.len) { return 0; }
        return this.get(i) + this.sumFrom(i + 1);
    }

    T sum() { return this.sumFrom(0); }
};

class Application {
    int32 main() {
        List<int32> ints;
        ints.push(10);
        ints.push(20);
        ints.push(30);

        List<int8> bytes;
        bytes.push(1);
        bytes.push(2);
        bytes.push(3);
        bytes.push(4);

        return ints.sum() + (int32)bytes.sum();  // 60 + 10 = 70
    }
};
