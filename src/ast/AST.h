#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../Type.h"

namespace rcc {

// --- Expressions ------------------------------------------------------

enum class ExprKind {
    IntLit,
    FloatLit,
    Var,
    Index,        // name[lhs]
    Assign,       // name = rhs, or name[lhs] = rhs if lhs is set
    DerefAssign,  // *lhs = rhs
    // name op= rhs (or name[lhs] op= rhs); `op` is the operator with its
    // trailing '=' stripped. Kept as its own node, not desugared, because the
    // index/pointer target must be evaluated once and postfix '++'/'--' needs
    // the old value available between the load and the store.
    CompoundAssign,
    CompoundDerefAssign,  // *lhs op= rhs
    Unary,        // '-', '!', '*' (deref), '&' (address-of)
    Binary,       // + - * / % == != < <= > >= && ||
    Call,
    CallPtr,      // (lhs)(args): callee is a computed address, not a name
    Cast,         // (type)rhs
    Sizeof,       // sizeof(type) or sizeof(rhs), per sizeofIsType
    StringLit,    // decoded bytes stored in `name`
    Ternary,      // lhs ? rhs : elseExpr
    // lhs.name, lhs->name (viaPointer selects which), or lhs.name[memberIndex]
    // / lhs->name[memberIndex] when memberIndex is set (a member that's
    // itself an array, indexed in the same step).
    MemberAccess,
    // Assignment-target counterparts of MemberAccess: lhs.name = rhs (or
    // lhs.name[memberIndex] = rhs), kept distinct from CompoundMemberAssign
    // the same way Assign/CompoundAssign already are.
    MemberAssign,
    CompoundMemberAssign,  // lhs.name op= rhs (or indexed); `op` as CompoundAssign.
};

struct Expr {
    ExprKind kind;
    int line = 0;

    long intValue = 0;        // IntLit
    double floatValue = 0;      // FloatLit
    Type type;                 // IntLit/FloatLit's suffix type; Cast/Sizeof's operand/measured type
    bool sizeofIsType = false;  // Sizeof: true -> `type` is measured, false -> `rhs` is (unevaluated)
    bool yieldOld = false;      // CompoundAssign(DerefAssign): true only for postfix '++'/'--'
    bool viaPointer = false;    // MemberAccess/MemberAssign(CompoundMemberAssign): '->' vs '.'
    std::string name;         // Var / Index / Assign target / Call callee / StringLit bytes /
                                // MemberAccess/MemberAssign(CompoundMemberAssign) member name
    std::string op;           // Unary / Binary / CompoundAssign(DerefAssign/MemberAssign) operator text
    std::unique_ptr<Expr> lhs;  // Binary lhs, Index/Assign(CompoundAssign) subscript, DerefAssign
                                 // (CompoundDerefAssign) pointer, CallPtr callee, Ternary condition,
                                 // MemberAccess/MemberAssign(CompoundMemberAssign) base expression
    // Index/Assign(CompoundAssign) on a multi-dimensional array (`a[i][j]`):
    // every subscript in source order, including the first (which `lhs`
    // above also holds, for a plain one-dimensional access). Empty for a
    // one-dimensional access - IRBuilder falls back to `lhs` alone then.
    std::vector<std::unique_ptr<Expr>> indices;
    std::unique_ptr<Expr> rhs;                  // Binary rhs, Assign(DerefAssign/CompoundAssign) value,
                                                  // Unary/Cast operand, Sizeof expression, Ternary then-branch,
                                                  // MemberAssign/CompoundMemberAssign value
    std::unique_ptr<Expr> elseExpr;              // Ternary else-branch
    // MemberAccess/MemberAssign(CompoundMemberAssign): set only when the
    // member itself is indexed in the same step (`s.arr[i]`/`p->arr[i]`).
    std::unique_ptr<Expr> memberIndex;
    std::vector<std::unique_ptr<Expr>> args;    // Call / CallPtr arguments
};

using ExprPtr = std::unique_ptr<Expr>;

// --- Statements ---------------------------------------------------------

// Array initializer element: a literal value, or a bare name standing for
// that function/global's own address (the dispatch-table idiom).
struct ArrayInitElem {
    bool isSymbol = false;
    long value = 0;            // literal value, when !isSymbol && !isFloat
    std::string symbolName;     // identifier text, when isSymbol
    bool isFloat = false;       // value is a float/double literal, when !isSymbol
    double floatValue = 0;      // literal value, when !isSymbol && isFloat
};

enum class StmtKind {
    Block,
    If,
    While,
    Switch,
    Return,
    Break,
    Continue,
    LocalDecl,
    ExprStmt,
    Empty,
    Asm,  // raw target text, emitted verbatim
    Label,  // `name: thenStmt` - see Stmt::declName/thenStmt
    Goto,   // `goto name;` - see Stmt::declName
};

struct Stmt;

// One `case N:`/`default:` label and the statements that follow it, up to
// (not including) the next label - see Stmt::cases. Real C fallthrough:
// nothing here marks where a case's statements end, so control simply
// keeps going into the next label's statements unless a `break` (or
// `return`) stops it first, same as the source order IRBuilder sees them in.
struct SwitchCase {
    bool isDefault = false;
    long value = 0;  // case constant, meaningful when !isDefault
    std::vector<std::unique_ptr<Stmt>> body;
};

struct Stmt {
    StmtKind kind;
    int line = 0;

    std::vector<std::unique_ptr<Stmt>> body;   // Block
    ExprPtr cond;                                // If / While / Switch (the switched-on expression)
    std::unique_ptr<Stmt> thenStmt, elseStmt;    // If; thenStmt also doubles as Label's wrapped statement
    std::unique_ptr<Stmt> loopBody;              // While
    // `for(init;cond;post)` desugars to `{ init; while(cond) ... }` with
    // `post` kept separate from loopBody so `continue` still runs it before
    // retesting cond. Null for a real `while`.
    std::unique_ptr<Stmt> postStmt;              // While (for-loop desugaring only)
    std::vector<SwitchCase> cases;                // Switch: case/default labels, in source order
    std::string declName;                        // LocalDecl name; Label's own name; Goto's target name
    Type type;                                     // LocalDecl: declared type (scalar, or array element type)
    ExprPtr initOrReturnOrExpr;                   // LocalDecl init / Return value / ExprStmt expr
    int arraySize = 0;                            // LocalDecl: >0 means an array of this many words
    // LocalDecl: declared dimension sizes for a multi-dimensional array
    // (e.g. {3,4} for `int a[3][4]`), product == arraySize; empty or a
    // single element for an ordinary one-dimensional array.
    std::vector<int> arrayDims;
    std::vector<ArrayInitElem> arrayInit;         // LocalDecl array: initializer (padded with 0s)
    std::string asmText;                           // Asm: raw text between the braces, verbatim
    // LocalDecl: 'static' storage duration - initOrReturnOrExpr (if set) must be a
    // compile-time-constant IntLit, evaluated once rather than on every call.
    bool isStatic = false;
    // LocalDecl: 'const' - writing to this name after its declaration is rejected.
    bool isConst = false;
    // LocalDecl: 'register' - accepted, not acted on (never set alongside isStatic;
    // the grammar doesn't allow both on the same declaration).
    bool isRegister = false;
    // LocalDecl: 'volatile' - every read/write of this name is a real access;
    // see docs/language.md's "Volatile declarations" section.
    bool isVolatile = false;
    // Block: wraps a comma-separated declarator group (`int a, b;`) sharing
    // one source statement - like Label's own wrapped statement, this
    // doesn't open a real C scope of its own, so IRBuilder must build it
    // without push/popScope, leaving each declarator visible to whatever
    // follows in the real enclosing block.
    bool isDeclGroup = false;
};

using StmtPtr = std::unique_ptr<Stmt>;

// --- Top level ------------------------------------------------------------

struct Param {
    std::string name;
    Type type;
    bool isConst = false;    // 'const': writing to this parameter is rejected
    bool isRegister = false; // 'register': accepted, not acted on
    bool isVolatile = false; // 'volatile': every read/write of this name is a real access
};

struct FunctionDecl {
    std::string name;
    Type returnType;  // unused (stays default-Int) when isVoid is true
    bool isVoid = false;  // 'void' return type: the function returns no value
    std::vector<Param> params;
    std::unique_ptr<Stmt> body;  // null for a prototype-only or 'extern' declaration
    int line = 0;
    bool hasAddress = false;  // '@' address given explicitly
    long address = 0;
    std::string sourceFile;  // originating .c file

    bool isExternDecl = false;  // 'extern': defined in another file
    bool isPrototype = false;   // bodyless, non-'extern' declaration
    bool isStatic = false;      // 'static': internal linkage, not externally resolvable

    // '@nonrecursive': the programmer's assertion that this function is
    // never active twice at once (no direct/indirect recursion, no
    // reentry while already running) - see docs/language.md's
    // "Non-recursion" section and IRBuilder.cpp's own same-file call-graph
    // check of it.
    bool isNonRecursive = false;

    // '@inline_args': like '@nonrecursive' (and implies it - the grammar
    // only allows one '@' tag, so this one subsumes the other rather than
    // requiring both spelled out), but ALSO asserts the pdp7 backend may
    // give this function a second, narrower calling convention for a
    // call site whose own trailing arguments (everything after the
    // first) are all compile-time constants: those arguments are then
    // passed as literal words inline in the caller's own instruction
    // stream, right after the call, instead of through named Param
    // cells - see Pdp7Codegen.cpp's own "_lit" entry point comment. Not
    // meaningful, and not usable, on a function with fewer than 2
    // params (nothing to pass this way).
    bool isInlineArgsEligible = false;
};

struct GlobalVar {
    std::string name;
    Type type;                     // scalar type, or array element type
    bool hasInit = false;
    bool hasFloatInit = false;   // the initializer literal was spelled as a float (has a '.'/exponent)
    long initValue = 0;
    double floatInitValue = 0;   // valid only when hasFloatInit
    int line = 0;
    int arraySize = 0;            // >0 means an array of this many words
    // Declared dimension sizes for a multi-dimensional array (product ==
    // arraySize); empty or a single element for an ordinary one-dimensional
    // array - see Stmt::arrayDims's own comment.
    std::vector<int> arrayDims;
    std::vector<ArrayInitElem> arrayInit;  // array initializer (padded with 0s); unused for scalars
    bool hasAddress = false;       // '@' address given explicitly
    long address = 0;
    std::string sourceFile;        // originating .c file

    bool isExternDecl = false;  // 'extern': data defined in another file
    bool isStatic = false;      // 'static': internal linkage, not externally resolvable
    bool isConst = false;       // 'const': writing to this name after initialization is rejected
    bool isVolatile = false;    // 'volatile': every read/write of this name is a real access
};

// One field of a struct definition, in declaration order; `type` carries
// only `structTag` when it's itself a struct (BuildAst has no TypeWidths,
// so size/alignment resolution happens later, in IRBuilder).
struct StructMemberDecl {
    std::string name;
    Type type;
    int arraySize = 0;  // 0 = scalar member
    int line = 0;
};

struct StructDecl {
    std::string tag;
    std::vector<StructMemberDecl> members;
    bool packed = false;  // '@packed': no inter-member padding, align = 1
    int line = 0;
    std::string sourceFile;
    // 'union' rather than 'struct': every member overlaps byte offset 0,
    // sized to the widest one - see StructLayout.cpp's computeUnionLayout()
    // and BuildAst.cpp's buildAggregateDecl(). Shares this same struct (and
    // Program::structs, and the struct/union tag namespace) rather than
    // its own AST node and Program vector, since every other field here
    // means the exact same thing either way.
    bool isUnion = false;
};

struct Program {
    std::vector<FunctionDecl> functions;
    std::vector<GlobalVar> globals;
    std::vector<StructDecl> structs;
};

}  // namespace rcc
