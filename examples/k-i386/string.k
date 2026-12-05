// K has no char/string literals and no built-in string type (see
// docs/k-language.md) - a "string" here is just a fixed-capacity int8
// array plus an explicit length, same representation C would use
// without a null terminator. 'data's own '= [0*]' (the fill shorthand
// - "Static arrays") is its default (every scalar array field needs
// one, same rule as a plain scalar field - see "Class field
// defaults"), so each byte still has to be set one at a time with its
// own ASCII code after that, and summing
// its bytes recurses instead of looping (K has no loop statement) -
// each step is its own method call on 'this', the one receiver shape
// a method call can always take (see docs/k-language.md's "Classes
// and generics").
//
// K is fully OO, so 'Application's own 'main' method is the program's
// entry point (see docs/k-language.md) - this is a separate,
// self-contained program from main.k, not a library main.k links
// against: KFrontend.cpp registers a file's classes to that file
// alone, so a class has to be declared and used in the same .k file -
// see test.py for how both get built and run.

class String {
    int8 data[16] = [0*];
    int32 len = 0;

    int32 length() { return this.len; }
    int8 charAt(int32 i) { return this.data[i]; }
    void setChar(int32 i, int8 c) { this.data[i] = c; }
    void setLength(int32 n) { this.len = n; }

    // Recursive sum of the ASCII codes from index i to length()-1.
    int32 sumFrom(int32 i) {
        if (i >= this.len) { return 0; }
        return (int32)this.charAt(i) + this.sumFrom(i + 1);
    }

    int32 sum() { return this.sumFrom(0); }
};

class Application {
    int32 main() {
        String s;
        s.setLength(3);
        s.setChar(0, 72);  // 'H'
        s.setChar(1, 73);  // 'I'
        s.setChar(2, 33);  // '!'
        return s.sum();    // 72 + 73 + 33 = 178
    }
};
