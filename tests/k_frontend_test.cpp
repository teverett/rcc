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

// Plain functions, globals, locals, arrays, if/else, arithmetic/
// relational/logical operators, and casts/sizeof - the straight-line
// part of the frontend, every construct mapping onto an existing AST
// node with no classes/generics involved.
void testPlainFunctionsAndArrays() {
    compileK(
        "int32 limit = 5;\n"
        "int32 clampOrDouble(int32 x) {\n"
        "    if (x > limit) { return limit; }\n"
        "    else { return x * 2; }\n"
        "}\n"
        "int32 main() {\n"
        "    int32 arr[4] = [0, 0, 0, 0];\n"
        "    int32 i = 0;\n"
        "    arr[i] = clampOrDouble(3);\n"
        "    arr[1] = (int8)sizeof(int32) + (arr[0] >= 2 && 1 || 0);\n"
        "    int32 total = arr[0] + arr[1];\n"
        "    return total;\n"
        "}\n");
}

// A non-generic class: fields, 'this' inside a method, a plain field
// read/write, and a method call on a local variable - lowers onto a
// StructDecl plus one free FunctionDecl per method (ensureStructInstantiated/
// lowerMethodBody), the hidden 'this' pointer threaded through
// MemberAccess just like a real C '->' would be.
void testNonGenericClassAndMethodCall() {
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
        "int32 main() {\n"
        "    Point p;\n"
        "    p.x = 1;\n"
        "    p.y = 2;\n"
        "    p.move(3, 4);\n"
        "    return p.sum();\n"
        "}\n");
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
        "int32 main() {\n"
        "    Box<int32> a;\n"
        "    Box<int8> b;\n"
        "    a.set(100);\n"
        "    b.set(5);\n"
        "    return a.get() + b.get();\n"
        "}\n");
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
        "int32 main() {\n"
        "    Counter cs[3];\n"
        "    cs[1].bump();\n"
        "    cs[1].bump();\n"
        "    return cs[1].n;\n"
        "}\n");
}

// Frontend-level errors - things only KFrontend.cpp itself rejects
// (unknown method, whole-class assignment, class-typed return/param,
// and a wrong type-argument count), not something IRBuilder would
// otherwise catch.
void testFrontendLevelErrors() {
    requireThrows(
        [] {
            compileK(
                "class Point { int32 x = 0; };\n"
                "int32 main() { Point p; p.missing(); return 0; }\n");
        },
        "has no method");

    requireThrows(
        [] {
            compileK(
                "class Point { int32 x = 0; };\n"
                "int32 main() { Point a; Point b; a = b; return 0; }\n");
        },
        "can't assign to a class value as a whole");

    requireThrows(
        [] {
            compileK("class Point { int32 x = 0; };\n"
                     "Point make() { Point p; return p; }\n"
                     "int32 main() { return 0; }\n");
        },
        "can't be a class type");

    requireThrows(
        [] {
            compileK("class Box<T> { T value; };\n"
                     "int32 main() { Box<int32, int8> b; return 0; }\n");
        },
        "needs 1 type argument(s), got 2");
}

// Every scalar variable declaration needs an initializer (K requires
// one, unlike C) - 'int8 x = 0;' is valid, 'int8 x;' is a compile
// error, for both a local and a global; a class-typed declaration is
// unaffected (it still can't have an initializer at all - see
// testFrontendLevelErrors' own "can't assign to a class value" case
// for why one couldn't be given meaning anyway).
void testMandatoryInitializers() {
    compileK(
        "int8 g = 0;\n"
        "int32 main() {\n"
        "    int8 x = 0;\n"
        "    return (int32)x + (int32)g;\n"
        "}\n");

    requireThrows(
        [] {
            compileK("int32 main() { int8 x; return (int32)x; }\n");
        },
        "needs an initializer");

    requireThrows(
        [] {
            compileK("int8 g;\n"
                     "int32 main() { return (int32)g; }\n");
        },
        "needs an initializer");
}

// Static array initializers (`T name[N] = [v0, v1, ...];`, every
// element a compile-time constant) - a global and a local, plus the
// same "every array needs one" rule the mandatory-initializer tests
// above cover for scalars, and the element-count mismatch check. An
// array of a class type is exempt (no literal syntax for a class
// value to put in the list), same as a bare class-typed scalar is
// exempt from needing one at all.
void testStaticArrayInitializers() {
    compileK(
        "int32 g[3] = [10, 20, 30];\n"
        "int32 main() {\n"
        "    int32 a[4] = [1, 2, 3, 4];\n"
        "    return a[0] + a[1] + a[2] + a[3] + g[0] + g[1] + g[2];\n"
        "}\n");

    compileK(
        "class Counter { int32 n = 0; };\n"
        "int32 main() { Counter cs[3]; return 0; }\n");

    requireThrows(
        [] {
            compileK("int32 main() { int32 a[3]; return a[0]; }\n");
        },
        "needs an initializer");

    requireThrows(
        [] {
            compileK("int32 main() { int32 a[3] = [1, 2]; return a[0]; }\n");
        },
        "is declared with size 3 but its initializer has 2 element(s)");

    requireThrows(
        [] {
            compileK("class Counter { int32 n = 0; };\n"
                     "int32 main() { Counter cs[3] = [1, 2, 3]; return 0; }\n");
        },
        "an array of a class type can't have an initializer");
}

// Every scalar class field needs an initializer too (buildClassField),
// which doubles as its default value whenever a local of that class -
// or an element of a local array of one - is declared (defaultInitStmtsForVar/
// defaultInitStmtsForArrayElem), the only stand-in K has for a
// constructor. An array field or a nested class-typed field is exempt
// from needing one, in exchange for never being allowed one (no
// literal syntax for either), and a global's own defaults have to all
// be 0 (K has no way to run initialization code before main, and an
// uninitialized global is zero-filled regardless).
void testClassFieldDefaults() {
    compileK(
        "class Counter {\n"
        "    int32 n = 5;\n"
        "    int32 get() { return this.n; }\n"
        "};\n"
        "int32 main() {\n"
        "    Counter c;\n"
        "    Counter cs[3];\n"
        "    return c.get() + cs[0].n + cs[1].n + cs[2].n;\n"
        "}\n");

    // A global of a class type whose every default is 0 is fine - BSS
    // zero-fill already matches it, with nothing to apply.
    compileK("class Counter { int32 n = 0; };\n"
             "Counter g;\n"
             "int32 main() { return g.n; }\n");

    requireThrows(
        [] {
            compileK("class Counter { int32 n; };\n"
                     "int32 main() { Counter c; return c.n; }\n");
        },
        "needs an initializer");

    requireThrows(
        [] {
            compileK("class Bad { int32 arr[4] = [1, 2, 3, 4]; };\n"
                     "int32 main() { Bad b; return 0; }\n");
        },
        "a class field array can't have an initializer");

    requireThrows(
        [] {
            compileK("class Inner { int32 n = 0; };\n"
                     "class Outer { Inner inner = 0; };\n"
                     "int32 main() { Outer o; return 0; }\n");
        },
        "a class-typed field can't have an initializer");

    requireThrows(
        [] {
            compileK("class Counter { int32 n = 5; };\n"
                     "Counter g;\n"
                     "int32 main() { return g.n; }\n");
        },
        "is a global of a class type with a non-zero default");
}

}  // namespace

int main() {
    try {
        testPlainFunctionsAndArrays();
        testNonGenericClassAndMethodCall();
        testGenericClassTwoInstantiations();
        testMethodCallOnArrayElement();
        testFrontendLevelErrors();
        testMandatoryInitializers();
        testStaticArrayInitializers();
        testClassFieldDefaults();
    } catch (const std::exception &e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    std::cout << "k_frontend_test: all tests passed\n";
    return 0;
}
