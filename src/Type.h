#pragma once

#include <string>

namespace rcc {

// Fixed ISO C conversion-rank order (char .. long long .. double), used by
// commonType(), independent of any target's actual storage widths. Struct,
// Union, and Void are never an arithmetic operand (buildExpr rejects that
// before rank() or commonType() would see it), so their placement in the
// rank order is otherwise unused. Float/Double outrank every integer type
// per the usual arithmetic conversions, with Double outranking Float.
//
// Void is only ever a pointee (ptrDepth >= 1, i.e. `void*`) - a Type with
// base == Void and ptrDepth == 0 is the incomplete `void` itself, which
// buildExpr/IRBuilder reject anywhere a value (not just a pointer target)
// is needed, the same way they already reject a by-value Struct/Union.
enum class BaseType { Char, Short, Int, Long, LongLong, Float, Double, Struct, Void, Union };

// A pointer is the same Type as its ultimate pointee, with `ptrDepth`
// counting levels of pointer-to (char* = {Char, false, 1}, int** =
// {Int, false, 2}); base/isUnsigned always describe the pointee, never the
// pointer itself (whose own storage is always one native int's width).
// ptrDepth == 0 means an ordinary, non-pointer value.
//
// base == Struct or Union: structTag names the tag; structSize/structAlign
// are the resolved, target-specific storage size and required alignment
// (in this target's storage units) - a struct's own size is the sum of its
// members' (plus padding); a union's is the widest member's, every member
// starting at byte offset 0 (see StructLayout.cpp's computeStructLayout()/
// computeUnionLayout()). BuildAst.cpp sets only structTag, since it runs
// with no TypeWidths in scope; IRBuilder fills structSize/structAlign in
// via resolveStructType() once the target's widths are known.
struct Type {
    BaseType base = BaseType::Int;
    bool isUnsigned = false;
    int ptrDepth = 0;
    std::string structTag;
    int structSize = 0;
    int structAlign = 0;

    // A constructor (rather than plain aggregate init) so every existing
    // `Type{base, isUnsigned}` call site - none of which know or care about
    // structTag/structSize/structAlign - keeps compiling warning-free.
    Type() = default;
    Type(BaseType b, bool u = false, int depth = 0) : base(b), isUnsigned(u), ptrDepth(depth) {}

    bool operator==(const Type &other) const {
        return base == other.base && isUnsigned == other.isUnsigned && ptrDepth == other.ptrDepth &&
               structTag == other.structTag;
    }
    bool operator!=(const Type &other) const { return !(*this == other); }
};

// One target's storage unit for each type: bytes for a byte-addressable
// backend, or the native word for a word-addressed one (e.g. pdp7).
//
// floatUnits/doubleUnits default to 0, meaning "this backend doesn't support
// the type" (see Backend::floatSupport() in codegen/Codegen.h) - a backend
// that does support float/double must set these explicitly; the 0 default
// means every backend not yet migrated hard-fails on float/double rather
// than silently miscompiling.
struct TypeWidths {
    int charUnits;
    int shortUnits;
    int intUnits;
    int longUnits;
    int longLongUnits;
    int unitBits = 8;  // bits in one storage unit
    int pointerUnits = 0;  // 0 uses intUnits
    int floatUnits = 0;    // 0 = float unsupported on this backend
    int doubleUnits = 0;   // 0 = double unsupported on this backend
    // Appended, not inserted earlier (same reasoning as floatUnits/
    // doubleUnits's own placement above - every existing positional
    // `TypeWidths{...}`/`typeWidths()` call site keeps compiling
    // unchanged). false by default: a call through a computed function
    // address ((expr)(args)) with any arguments hard-fails on a backend
    // that hasn't set this, the same safe-default pattern floatUnits==0
    // uses - rather than silently miscompiling one whose genCallPtr()
    // hasn't been taught to push them yet. See IRBuilder.cpp's own
    // ExprKind::CallPtr case.
    bool supportsCallPtrArgs = false;
};

// Char=0 .. Double=6 (Struct/Union/Void are never ranked - see BaseType's own comment).
int rank(BaseType base);

// Storage units of type `t` on this target. A pointer always occupies one
// native int regardless of pointee; only a dereference's width depends on
// the pointee type.
int widthOf(Type t, const TypeWidths &widths);

// A struct or union object itself, as opposed to a pointer to one (whose
// base/structTag describe the pointee but which is laid out like any other
// pointer). Named for struct, the more common case - every call site means
// "either", not "struct specifically".
inline bool isAggregateValue(const Type &t) {
    return (t.base == BaseType::Struct || t.base == BaseType::Union) && t.ptrDepth == 0;
}

// Usual arithmetic conversions for a binary operator's two operands:
// greater rank wins, equal rank unsigned wins. Does not promote either
// operand first (callers promote sub-Int operands themselves) and is not
// meaningful on a pointer operand (buildExpr special-cases those first).
Type commonType(Type a, Type b);

inline bool isPointer(Type t) { return t.ptrDepth > 0; }

// Error to call on a non-pointer.
inline Type pointeeOf(Type t) {
    t.ptrDepth--;
    return t;
}

inline Type pointerTo(Type t) {
    t.ptrDepth++;
    return t;
}

}  // namespace rcc
