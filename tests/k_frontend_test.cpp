#include "frontend/k/KFrontend.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

#include "ir/IRBuilder.h"
#include "ir/IRValidator.h"

namespace {

// Byte-addressable, 4-byte-int widths - enough for buildIR's own
// sizeof/frame-layout math; no backend/codegen is exercised here.
rcc::TypeWidths testWidths() {
    rcc::TypeWidths w;
    w.charUnits = 1;
    w.shortUnits = 2;
    w.intUnits = 4;
    w.longUnits = 8;
    w.longLongUnits = 8;
    return w;
}

// Parses `source` as one K file and returns the resulting AST Program -
// throws on a syntax or lowering error, same as the real driver's own
// frontend.parseAndMergeFile() call would.
rcc::Program parseK(const std::string &source) {
    auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    std::filesystem::path path = std::filesystem::temp_directory_path() / ("rcc-k-test-" + std::to_string(suffix) + ".k");
    {
        std::ofstream file(path);
        if (!file) throw std::runtime_error("could not create K test source");
        file << source;
    }
    rcc::KFrontend frontend;
    rcc::Program prog;
    try {
        frontend.parseAndMergeFile(path.string(), {}, {}, prog);
        std::filesystem::remove(path);
    } catch (...) {
        std::filesystem::remove(path);
        throw;
    }
    return prog;
}

// Lowers `source` all the way through buildIR + validateIRSyntax, same
// pipeline stage every other frontend's output goes through - throws on
// any semantic error (undefined name, redeclaration, ...).
void compileK(const std::string &source) {
    rcc::Program prog = parseK(source);
    rcc::ir::Program ir = rcc::buildIR(prog, testWidths());
    rcc::validateIRSyntax(ir);
}

void requireThrows(const std::function<void()> &action, const std::string &expectedSubstring) {
    try {
        action();
    } catch (const std::exception &e) {
        std::string what = e.what();
        if (what.find(expectedSubstring) == std::string::npos) {
            throw std::runtime_error("expected an error containing '" + expectedSubstring + "', got: " + what);
        }
        return;
    }
    throw std::runtime_error("expected an exception containing: " + expectedSubstring);
}

// K is fully OO: no standalone functions or data, so every test program
// wraps its logic in a class, and the one named 'Application' with a
// 'main' method is the program's entry point (KFrontend.cpp's own
// buildEntryPoint synthesizes the real free 'main' every Codegen looks
// for, around an auto-built Application instance). This one exercises
// fields, 'this', a plain field read/write, an unqualified call inside
// a method (sugar for 'this.method(...)' - see lowerPostfixChain's own
// comment), arrays, if/else, and arithmetic/relational/logical operators.
void testApplicationEntryPointAndPlainMembers() {
    compileK(
        "class Application {\n"
        "    int32 limit = 5;\n"
        "    int32 clampOrDouble(int32 x) {\n"
        "        if (x > this.limit) { return this.limit; }\n"
        "        else { return x * 2; }\n"
        "    }\n"
        "    int32 main() {\n"
        "        int32 arr[4] = [0, 0, 0, 0];\n"
        "        int32 i = 0;\n"
        "        arr[i] = clampOrDouble(3);\n"
        "        arr[1] = (int8)sizeof(int32) + (arr[0] >= 2 && 1 || 0);\n"
        "        int32 total = arr[0] + arr[1];\n"
        "        return total;\n"
        "    }\n"
        "};\n");
}

// A non-Application, non-generic class: fields, 'this' inside a method,
// a plain field read/write, and a method call on a local variable -
// lowers onto a StructDecl plus one free FunctionDecl per method
// (ensureStructInstantiated/lowerMethodBody), the hidden 'this' pointer
// threaded through MemberAccess just like a real C '->' would be. Only
// reachable because Application.main uses it - a class never named
// from Application (directly or transitively) emits nothing.
void testOrdinaryClassAndMethodCall() {
    compileK(
        "class Point {\n"
        "    int32 x = 0;\n"
        "    int32 y = 0;\n"
        "    int32 sum() {\n"
        "        return this.x + this.y;\n"
        "    }\n"
        "    void move(int32 dx, int32 dy) {\n"
        "        this.x = this.x + dx;\n"
        "        this.y = this.y + dy;\n"
        "    }\n"
        "};\n"
        "class Application {\n"
        "    int32 main() {\n"
        "        Point p;\n"
        "        p.x = 1;\n"
        "        p.y = 2;\n"
        "        p.move(3, 4);\n"
        "        return p.sum();\n"
        "    }\n"
        "};\n");
}

// A generic class instantiated twice with different type arguments -
// each instantiation monomorphizes onto its own mangled struct/methods
// (Box_int32/Box_int8), built exactly once each (ensureStructInstantiated's
// own instantiatedTags_ memo) even though both are named from main.
void testGenericClassTwoInstantiations() {
    compileK(
        "class Box<T> {\n"
        "    T value = 0;\n"
        "    T get() { return this.value; }\n"
        "    void set(T v) { this.value = v; }\n"
        "};\n"
        "class Application {\n"
        "    int32 main() {\n"
        "        Box<int32> a;\n"
        "        Box<int8> b;\n"
        "        a.set(100);\n"
        "        b.set(5);\n"
        "        return a.get() + b.get();\n"
        "    }\n"
        "};\n");
}

// A method call on an array element (`arr[i].method()`) - the other
// shape rcc's own '&' can take the address of (buildAddressableOperand),
// alongside a plain variable - see methodCallChain's own comment.
void testMethodCallOnArrayElement() {
    compileK(
        "class Counter {\n"
        "    int32 n = 0;\n"
        "    void bump() { this.n = this.n + 1; }\n"
        "};\n"
        "class Application {\n"
        "    int32 main() {\n"
        "        Counter cs[3];\n"
        "        cs[1].bump();\n"
        "        cs[1].bump();\n"
        "        return cs[1].n;\n"
        "    }\n"
        "};\n");
}

// Frontend-level errors - things only KFrontend.cpp itself rejects
// (unknown method, whole-class assignment, class-typed return/param,
// a wrong type-argument count, and the two Application-specific entry
// point rules), not something IRBuilder would otherwise catch.
void testFrontendLevelErrors() {
    requireThrows(
        [] {
            compileK(
                "class Point { int32 x = 0; };\n"
                "class Application { int32 main() { Point p; p.missing(); return 0; } };\n");
        },
        "has no method");

    requireThrows(
        [] {
            compileK(
                "class Point { int32 x = 0; };\n"
                "class Application { int32 main() { Point a; Point b; a = b; return 0; } };\n");
        },
        "can't assign to a class value as a whole");

    requireThrows(
        [] {
            compileK("class Point { int32 x = 0; };\n"
                     "class Application {\n"
                     "    Point make() { Point p; return p; }\n"
                     "    int32 main() { return 0; }\n"
                     "};\n");
        },
        "can't be a class type");

    requireThrows(
        [] {
            compileK("class Box<T> { T value; };\n"
                     "class Application { int32 main() { Box<int32, int8> b; return 0; } };\n");
        },
        "needs 1 type argument(s), got 2");

    requireThrows(
        [] { compileK("class Application<T> { int32 main() { return 0; } };\n"); },
        "'Application' can't be generic");

    requireThrows(
        [] { compileK("class Application { int32 n = 0; };\n"); },
        "class 'Application' needs a 'main' method");

    requireThrows(
        [] { compileK("class Application { int32 main(int32 x) { return x; } };\n"); },
        "'Application.main' must take no parameters");

    requireThrows(
        [] { compileK("class Application { int32 main() { return foo(); } };\n"); },
        "'Application' has no method 'foo'");
}

// Every scalar variable declaration needs an initializer (K requires
// one, unlike C) - 'int8 x = 0;' is valid, 'int8 x;' is a compile
// error, for both a local and a class field; a class-typed declaration
// is unaffected (it still can't have an initializer at all - see
// testFrontendLevelErrors' own "can't assign to a class value" case
// for why one couldn't be given meaning anyway).
void testMandatoryInitializers() {
    compileK(
        "class Application {\n"
        "    int8 g = 0;\n"
        "    int32 main() {\n"
        "        int8 x = 0;\n"
        "        return (int32)x + (int32)this.g;\n"
        "    }\n"
        "};\n");

    requireThrows(
        [] {
            compileK("class Application { int32 main() { int8 x; return (int32)x; } };\n");
        },
        "needs an initializer");

    requireThrows(
        [] {
            compileK("class Application { int8 g; int32 main() { return (int32)this.g; } };\n");
        },
        "needs an initializer");
}

// Static array initializers (`T name[N] = [v0, v1, ...];`, every
// element a compile-time constant) - a local, plus the same "every
// array needs one" rule the mandatory-initializer tests above cover
// for scalars, and the element-count mismatch check. An array of a
// class type is exempt (no literal syntax for a class value to put in
// the list), same as a bare class-typed scalar is exempt from needing
// one at all. Also the fill shorthand (`[v*]`, exactly one value
// repeated across every element - evalArrayInit's own `ai->STAR()`
// branch), both as a local's own initializer and as a class field's
// own default (each element becoming the same repeated value).
void testStaticArrayInitializers() {
    compileK(
        "class Application {\n"
        "    int32 main() {\n"
        "        int32 a[4] = [1, 2, 3, 4];\n"
        "        return a[0] + a[1] + a[2] + a[3];\n"
        "    }\n"
        "};\n");

    compileK(
        "class Counter { int32 n = 0; };\n"
        "class Application { int32 main() { Counter cs[3]; return 0; } };\n");

    compileK(
        "class Application {\n"
        "    int32 main() {\n"
        "        int32 a[4] = [7*];\n"
        "        return a[0] + a[1] + a[2] + a[3];\n"  // 7*4 == 28
        "    }\n"
        "};\n");

    requireThrows(
        [] {
            compileK("class Application { int32 main() { int32 a[3]; return a[0]; } };\n");
        },
        "needs an initializer");

    requireThrows(
        [] {
            compileK("class Application { int32 main() { int32 a[3] = [1, 2]; return a[0]; } };\n");
        },
        "is declared with size 3 but its initializer has 2 element(s)");

    requireThrows(
        [] {
            compileK("class Counter { int32 n = 0; };\n"
                     "class Application { int32 main() { Counter cs[3] = [1, 2, 3]; return 0; } };\n");
        },
        "an array of a class type can't have an initializer");
}

// Every scalar class field needs an initializer too (buildClassField),
// which doubles as its default value whenever a local of that class -
// or an element of a local array of one - is declared (defaultInitStmtsForVar/
// defaultInitStmtsForArrayElem), the only stand-in K has for a
// constructor. A scalar *array* field needs one too (same rule), every
// element becoming its own default (`name.field[i] = ...;`), unrolled
// right alongside a plain scalar field's own default - the array
// literal syntax it uses is the only thing that was missing before;
// without it, an array field (a fixed-capacity buffer's own backing
// store, say) started out as uninitialized stack garbage the same way
// an uninitialized scalar field used to. A class-typed field, or an
// array of a class type, is still exempt from needing one, in exchange
// for never being allowed one (no literal syntax for either).
// Application's own fields are no different - buildEntryPoint applies
// its defaults to the auto-built instance exactly like any other local
// of a class type.
void testClassFieldDefaults() {
    compileK(
        "class Counter {\n"
        "    int32 n = 5;\n"
        "    int32 get() { return this.n; }\n"
        "};\n"
        "class Application {\n"
        "    int32 main() {\n"
        "        Counter c;\n"
        "        Counter cs[3];\n"
        "        return c.get() + cs[0].n + cs[1].n + cs[2].n;\n"
        "    }\n"
        "};\n");

    // Application's own field defaults are applied to the auto-built
    // instance the synthesized free 'main' creates.
    compileK("class Application {\n"
             "    int32 n = 7;\n"
             "    int32 main() { return this.n; }\n"
             "};\n");

    // A scalar array field's own default, applied per element, both
    // to a plain local of the class and to each element of a local
    // array of it.
    compileK(
        "class Buf {\n"
        "    int32 data[3] = [10, 20, 30];\n"
        "};\n"
        "class Application {\n"
        "    int32 main() {\n"
        "        Buf b;\n"
        "        Buf bs[2];\n"
        "        return b.data[0] + b.data[1] + b.data[2] + bs[0].data[2] + bs[1].data[0];\n"
        "    }\n"
        "};\n");

    // Same, using the fill shorthand (`[v*]`) for the field's own
    // default - every element of every instance gets the same value.
    compileK(
        "class Buf {\n"
        "    int32 data[3] = [5*];\n"
        "};\n"
        "class Application {\n"
        "    int32 main() { Buf b; return b.data[0] + b.data[1] + b.data[2]; }\n"  // 15
        "};\n");

    requireThrows(
        [] {
            compileK("class Counter { int32 n; };\n"
                     "class Application { int32 main() { Counter c; return c.n; } };\n");
        },
        "needs an initializer");

    requireThrows(
        [] {
            compileK("class Bad { int32 arr[4]; };\n"
                     "class Application { int32 main() { Bad b; return 0; } };\n");
        },
        "needs an initializer");

    requireThrows(
        [] {
            compileK("class Bad { int32 arr[4] = [1, 2, 3]; };\n"
                     "class Application { int32 main() { Bad b; return 0; } };\n");
        },
        "is declared with size 4 but its initializer has 3 element(s)");

    requireThrows(
        [] {
            compileK("class Inner { int32 n = 0; };\n"
                     "class Bad { Inner arr[4] = [1, 2, 3, 4]; };\n"
                     "class Application { int32 main() { Bad b; return 0; } };\n");
        },
        "a class field array of a class type can't have an initializer");

    requireThrows(
        [] {
            compileK("class Inner { int32 n = 0; };\n"
                     "class Outer { Inner inner = 0; };\n"
                     "class Application { int32 main() { Outer o; return 0; } };\n");
        },
        "a class-typed field can't have an initializer");
}

// `asm { ... }` (lowerAsm) - a raw-text escape hatch, same mechanism
// the C frontend uses (see docs/k-language.md's "Inline asm"): legal
// anywhere a statement is, an empty block is legal, and its text is
// checked eagerly against the shared rccasm grammar (AsmCheck.h) so a
// typo is reported at its own K source line rather than surfacing
// later as a backend exception.
void testAsmBlocks() {
    compileK(
        "class Application {\n"
        "    int32 main() {\n"
        "        int32 x = 40;\n"
        "        asm { mov eax, eax }\n"
        "        x = x + 2;\n"
        "        return x;\n"
        "    }\n"
        "};\n");

    // An empty block is legal (ASM_TEXT is optional in the grammar).
    compileK(
        "class Application {\n"
        "    int32 main() { asm {} return 0; }\n"
        "};\n");

    requireThrows(
        [] {
            compileK(
                "class Application {\n"
                "    int32 main() {\n"
                "        asm { mov eax, !!! }\n"
                "        return 0;\n"
                "    }\n"
                "};\n");
        },
        "asm { ... }: syntax error");
}

// `foreach (T x : arr) BODY` (lowerForeach) - K's only loop, over a
// real local array; desugars to an index-counted `while` (see its own
// header comment in KFrontend.cpp).
void testForeachLoops() {
    compileK(
        "class Application {\n"
        "    int32 main() {\n"
        "        int32 arr[3] = [1, 2, 3];\n"
        "        int32 sum = 0;\n"
        "        foreach (int32 x : arr) { sum = sum + x; }\n"
        "        return sum;\n"
        "    }\n"
        "};\n");

    // Nested foreach - the loop variables/indices of each must not
    // collide despite reusing the same synthetic index name.
    compileK(
        "class Application {\n"
        "    int32 main() {\n"
        "        int32 outer[2] = [1, 2];\n"
        "        int32 inner[2] = [10, 20];\n"
        "        int32 sum = 0;\n"
        "        foreach (int32 x : outer) {\n"
        "            foreach (int32 y : inner) { sum = sum + x * y; }\n"
        "        }\n"
        "        return sum;\n"
        "    }\n"
        "};\n");

    requireThrows(
        [] {
            compileK(
                "class Application {\n"
                "    int32 main() {\n"
                "        int32 n = 5;\n"
                "        foreach (int32 x : n) { return x; }\n"
                "        return 0;\n"
                "    }\n"
                "};\n");
        },
        "isn't an array");

    // An array parameter has no compile-time length - rejected rather
    // than iterating garbage.
    requireThrows(
        [] {
            compileK(
                "class Application {\n"
                "    int32 sum(int32 arr[]) {\n"
                "        int32 total = 0;\n"
                "        foreach (int32 x : arr) { total = total + x; }\n"
                "        return total;\n"
                "    }\n"
                "    int32 main() { return this.sum(this.buf); }\n"
                "    int32 buf[2] = [1, 2];\n"
                "};\n");
        },
        "no compile-time-known length");
}

}  // namespace

int main() {
    try {
        testApplicationEntryPointAndPlainMembers();
        testOrdinaryClassAndMethodCall();
        testGenericClassTwoInstantiations();
        testMethodCallOnArrayElement();
        testFrontendLevelErrors();
        testMandatoryInitializers();
        testStaticArrayInitializers();
        testClassFieldDefaults();
        testAsmBlocks();
        testForeachLoops();
    } catch (const std::exception &e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    std::cout << "k_frontend_test: all tests passed\n";
    return 0;
}
