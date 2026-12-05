#include "KFrontend.h"

#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "KLexer.h"
#include "KParser.h"
#include "ast/AsmCheck.h"

// ---------------------------------------------------------------------
// Lowers a KParser parse tree straight into rcc::AST - see
// docs/k-language.md for exactly what K is and KFrontend.h's own
// header comment for the overall shape. The one thing with no analog
// anywhere else in rcc: classes and generics (AST.h only has structs
// and plain functions, not either). This frontend lowers them itself,
// by monomorphization:
//
// - Every class is a template (its own type parameters, if any, plus
//   its member data/methods, kept as unresolved parse-tree nodes)
//   until the program actually names a concrete instantiation of it
//   (`Box<int32>`, or a bare `Point` for a non-generic class) - each
//   distinct instantiation (by its own mangled name, `ClassName` or
//   `ClassName_arg1_arg2...`) is then built exactly once: a StructDecl
//   for its fields, substituting each type parameter for its concrete
//   argument, plus one free FunctionDecl per method (mangled
//   `<tag>__<methodName>`), with an implicit pointer-to-struct `this`
//   parameter prepended. A class never named by any concrete
//   instantiation emits nothing - same "only what's actually used"
//   approach a C++ template takes.
// - `this` lowers onto that hidden pointer parameter directly - `this.x`
//   becomes a MemberAccess with viaPointer=true, no different from a
//   real C `p->x` once built, even though K's own syntax has no '->'
//   (or any pointer syntax at all) of its own.
// - A method call's receiver (`b.method(...)`) needs its own address to
//   pass as that hidden `this` argument - rcc's '&' (see IRBuilder.cpp's
//   buildAddressableOperand) only takes the address of a plain
//   variable or array element, so a method call's receiver is
//   restricted to exactly those two shapes, plus 'this' itself (already
//   a pointer, passed straight through, no further '&') - see
//   methodCallChain's own comment. Plain field *reads/writes* (not
//   method calls) aren't under this restriction and chain arbitrarily
//   deep (`a.b.c`), since MemberAccess's own base is a general
//   expression.
// - A class value can never be a function/method parameter or return
//   type, or the right- or left-hand side of a whole-value assignment:
//   rcc's own IR has no by-value struct calling convention ("only a
//   pointer to a struct/union is allowed in either position" -
//   IRBuilder.cpp's rejectIncompleteByValue) - checked here with a
//   clearer message where practical, left to IRBuilder's own check
//   otherwise (e.g. `a = b;` between two whole class values).
//
// K is fully OO - the grammar has nothing at top level besides a class
// (no free functions, no globals: see KParser.g4's own externalDecl),
// so a file's one way in is the class named `Application`'s `main`
// method, the program's entry point. Since every Codegen looks for a
// free function literally named `main` with no parameters (see
// IRBuilder.cpp's own "no 'main' function defined" check), that free
// `main` is synthesized here (buildEntryPoint) as a tiny wrapper: build
// an `Application` instance and call `Application__main` on it. An
// unqualified call inside any other method (`foo(...)`, no receiver) is
// sugar for `this.foo(...)` - see lowerPostfixChain's own comment -
// since there's no free-function namespace left for it to mean
// anything else.
//
// Registration is a single instantiation-triggered worklist rather than
// a multi-pass scan of top-level declarations (there are none to scan):
// every class is registered as a template first (classDecl needs no
// resolution to register), then buildEntryPoint instantiates
// `Application` (building its fields and every method's *signature*,
// queuing its *method bodies* rather than lowering them immediately)
// and drains that queue - itself possibly queuing more, for any class a
// method body is the first to reference - until nothing instantiated
// anywhere still has an un-lowered method body.
// ---------------------------------------------------------------------

namespace rcc {

namespace {

class CountingErrorListener : public antlr4::BaseErrorListener {
   public:
    void syntaxError(antlr4::Recognizer *, antlr4::Token *, size_t, size_t, const std::string &,
                      std::exception_ptr) override {
        count++;
    }
    int count = 0;
};

void err(int line, const std::string &srcPath, const std::string &msg) {
    throw std::runtime_error(srcPath + ": line " + std::to_string(line) + ": " + msg);
}

int lineOf(antlr4::ParserRuleContext *ctx) { return static_cast<int>(ctx->getStart()->getLine()); }

long parseIntLiteral(const std::string &text) {
    if (text.size() > 1 && (text[1] == 'x' || text[1] == 'X')) return std::stol(text.substr(2), nullptr, 16);
    return std::stol(text, nullptr, 10);
}

// --- AST construction helpers (no state needed) -------------------------

ExprPtr makeIntLit(long value, int line) {
    auto e = std::make_unique<Expr>();
    e->kind = ExprKind::IntLit;
    e->line = line;
    e->intValue = value;
    return e;
}

ExprPtr makeVar(const std::string &name, int line) {
    auto e = std::make_unique<Expr>();
    e->kind = ExprKind::Var;
    e->line = line;
    e->name = name;
    return e;
}

ExprPtr makeUnary(const std::string &op, ExprPtr rhs, int line) {
    auto e = std::make_unique<Expr>();
    e->kind = ExprKind::Unary;
    e->line = line;
    e->op = op;
    e->rhs = std::move(rhs);
    return e;
}

StmtPtr makeExprStmt(ExprPtr e, int line) {
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::ExprStmt;
    s->line = line;
    s->initOrReturnOrExpr = std::move(e);
    return s;
}

StmtPtr makeBlock(std::vector<StmtPtr> stmts, int line) {
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::Block;
    s->line = line;
    s->body = std::move(stmts);
    return s;
}

StmtPtr makeEmpty(int line) {
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::Empty;
    s->line = line;
    return s;
}

// A variable this frontend knows about: its scalar/class type, or (if
// `indexable`) the element type an array-shaped name of this kind
// (a real fixed array, or an array parameter - always a pointer under
// the hood, same as C) can be indexed into; see Chain::ArrayElem.
// `arrayLen` is the compile-time element count for a real local array
// (0 for a scalar, and also 0 for an array *parameter* - a bare pointer
// with no length of its own) - only `foreach` (lowerForeach) needs it.
struct VarInfo {
    Type type;
    bool indexable = false;
    Type elemType;
    int arrayLen = 0;
};

struct KParamSig {
    std::string name;
    Type type;
    bool indexable = false;
    Type elemType;
};

struct FuncSig {
    std::vector<KParamSig> params;
    bool isVoid = false;
    Type returnType;
};

// A class as declared, before any concrete instantiation names it -
// its own type parameters (empty for a non-generic class) plus the
// parse-tree node holding its members, resolved fresh for each
// distinct instantiation (see ensureStructInstantiated).
struct KClassTemplate {
    std::string name;
    std::vector<std::string> typeParams;
    KParser::ClassDeclContext *ctx = nullptr;
    int line = 0;
};

// One field's own default value(s) (see buildClassField's own comment)
// - a scalar field's `values` always holds exactly one element; an
// array field's holds one per element, in declaration order, same
// count as the field's own array size.
struct FieldDefault {
    std::string name;
    bool isArray = false;
    std::vector<long> values;
};

// One instantiation's methods, queued by ensureStructInstantiated once
// its struct and every method's signature are built, drained by
// drainPendingMethods once every free function's own signature is
// known too (see this file's own header comment).
struct PendingMethodWork {
    std::string tag;
    std::map<std::string, Type> env;
    std::vector<KParser::FunctionDefContext *> methodCtxs;
};

// One step of a postfix chain (`a[i].b.c(...)`, built left to right) -
// structural enough that the final step can be turned into either a
// read or (for the three shapes rcc's AST can assign to) an assignment,
// without re-walking the chain. See chainToRead/chainToAssign/
// chainToCompoundAssign.
struct Chain {
    enum Kind { PlainVar, ArrayElem, Member, Value } kind = Value;

    std::string varName;  // PlainVar, ArrayElem: the variable's own name
    bool isArrayVar = false;
    Type elemType;  // PlainVar: valid when isArrayVar - the element type
    ExprPtr indexExpr;  // ArrayElem: the subscript

    ExprPtr memberBase;  // Member: the already-built base expression
    bool memberBaseViaPointer = false;
    std::string memberField;
    ExprPtr memberIdx;  // Member: optional trailing index (field itself an array)

    ExprPtr value;  // Value: anything else (a call result, a literal, ...)

    Type type;  // this step's own value type
};

struct Typed {
    ExprPtr expr;
    Type type;
};

// Lowers one K source file straight into rcc::AST, appending to
// `combined_` - see this file's own header comment for the overall
// approach.
class Lowerer {
   public:
    Lowerer(std::string srcPath, Program &combined) : srcPath_(std::move(srcPath)), combined_(combined) {}

    void lowerProgram(KParser::ProgramContext *prog) {
        for (auto *ed : prog->externalDecl()) {
            if (auto *cd = ed->classDecl()) registerClassTemplate(cd);
        }
        // K is fully OO now - there's nothing at top level besides
        // classes, so the only way into the program is the one class
        // that's named as its entry point (see buildEntryPoint). A file
        // with no 'Application' class at all defines no 'main' - fine
        // for a library-style file never linked as its own executable,
        // caught downstream by IRBuilder's own "no 'main' function
        // defined" check if it ever is.
        if (classTemplates_.count("Application")) buildEntryPoint();
    }

   private:
    std::string srcPath_;
    Program &combined_;

    std::map<std::string, KClassTemplate> classTemplates_;
    std::set<std::string> instantiatedTags_;
    std::map<std::string, StructDecl> structDefs_;                      // tag -> fields, for lookups
    std::map<std::string, std::map<std::string, FuncSig>> classMethodSigs_;  // tag -> methodName -> sig
    // tag -> every scalar or scalar-array field's own default(s), in
    // declaration order - the only stand-in K has for a constructor
    // (see buildClassField's own comment); applied via
    // defaultInitStmtsForVar/defaultInitStmtsForArrayElem whenever a
    // local of this class (or an element of a local array of one) is
    // declared.
    std::map<std::string, std::vector<FieldDefault>> classFieldDefaults_;
    std::vector<PendingMethodWork> pendingMethodWork_;
    std::map<std::string, Type> typeParamEnv_;  // active while resolving one instantiation
    std::string currentClassTag_;               // non-empty while lowering a method body

    std::vector<std::map<std::string, VarInfo>> scopes_;  // local scope stack

    bool currentIsVoid_ = true;
    Type currentReturnType_;

    // --- Scoping ---------------------------------------------------------

    void pushScope() { scopes_.emplace_back(); }
    void popScope() { scopes_.pop_back(); }

    void declareLocal(const std::string &name, VarInfo info, int line) {
        if (scopes_.back().count(name)) err(line, srcPath_, "redefinition of '" + name + "'");
        scopes_.back()[name] = info;
    }

    const VarInfo *lookupVar(const std::string &name) {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto f = it->find(name);
            if (f != it->end()) return &f->second;
        }
        return nullptr;
    }

    const StructMemberDecl *findField(const std::string &tag, const std::string &field) {
        auto it = structDefs_.find(tag);
        if (it == structDefs_.end()) return nullptr;
        for (auto &m : it->second.members) {
            if (m.name == field) return &m;
        }
        return nullptr;
    }

    // --- Types -------------------------------------------------------------

    Type resolveTypeSpec(KParser::TypeSpecContext *ts) {
        if (ts->INT8_KW()) return Type{BaseType::Char};
        if (ts->INT16_KW()) return Type{BaseType::Short};
        if (ts->INT32_KW()) return Type{BaseType::Int};
        return Type{BaseType::Long};  // INT64_KW
    }

    Type resolveType(KParser::TypeContext *ctx) {
        int line = lineOf(ctx);
        if (auto *st = dynamic_cast<KParser::ScalarTypeContext *>(ctx)) return resolveTypeSpec(st->typeSpec());
        auto *nt = dynamic_cast<KParser::NamedTypeContext *>(ctx);
        std::string name = nt->Identifier()->getText();
        auto envIt = typeParamEnv_.find(name);
        if (envIt != typeParamEnv_.end()) {
            if (nt->typeArgs()) {
                err(line, srcPath_, "'" + name + "' is a type parameter here, not a class - it can't itself take type arguments");
            }
            return envIt->second;
        }
        std::vector<Type> argTypes;
        if (nt->typeArgs()) {
            for (auto *t : nt->typeArgs()->type()) argTypes.push_back(resolveType(t));
        }
        return ensureStructInstantiated(name, std::move(argTypes), line);
    }

    // Rejects a class type where rcc's IR requires a scalar (a function's
    // return type, or a by-value - i.e. non-array - parameter) - see this
    // file's own header comment.
    Type resolveScalarOnly(Type t, int line, const char *what) {
        if (t.base == BaseType::Struct) {
            err(line, srcPath_,
                std::string(what) +
                    " can't be a class type - rcc has no by-value struct calling convention; use an array of it "
                    "instead, or restructure the call through a method's own 'this'");
        }
        return t;
    }

    std::string mangleType(const Type &t) {
        switch (t.base) {
            case BaseType::Char: return "int8";
            case BaseType::Short: return "int16";
            case BaseType::Int: return "int32";
            case BaseType::Long: return "int64";
            case BaseType::Struct: return t.structTag;
            default: throw std::runtime_error("internal: K can't mangle this type");
        }
    }

    std::string mangleInstantiation(const std::string &className, const std::vector<Type> &args) {
        if (args.empty()) return className;
        std::string out = className;
        for (auto &a : args) out += "_" + mangleType(a);
        return out;
    }

    // --- Classes and generics: registration, monomorphization ------------

    void registerClassTemplate(KParser::ClassDeclContext *cd) {
        std::string name = cd->Identifier()->getText();
        int line = lineOf(cd);
        if (classTemplates_.count(name)) err(line, srcPath_, "redefinition of class '" + name + "'");
        KClassTemplate tpl;
        tpl.name = name;
        tpl.ctx = cd;
        tpl.line = line;
        if (cd->typeParams()) {
            for (auto *id : cd->typeParams()->Identifier()) tpl.typeParams.push_back(id->getText());
        }
        classTemplates_[name] = std::move(tpl);
    }

    FuncSig buildFunctionSigCommon(KParser::FunctionDefContext *fd) {
        FuncSig sig;
        auto *rt = fd->returnType();
        if (rt->VOID_KW()) {
            sig.isVoid = true;
        } else {
            sig.returnType = resolveScalarOnly(resolveType(rt->type()), lineOf(rt), "a function's return type");
        }
        if (fd->paramList() && !fd->paramList()->VOID_KW()) {
            for (auto *p : fd->paramList()->param()) sig.params.push_back(buildParamSig(p));
        }
        return sig;
    }

    KParamSig buildParamSig(KParser::ParamContext *p) {
        Type base = resolveType(p->type());
        auto *d = p->declarator();
        KParamSig ps;
        ps.name = d->Identifier()->getText();
        if (d->LBRACK()) {
            // An array parameter is a pointer under the hood (same as C) -
            // a struct element type is fine here, since it's then never a
            // by-value struct, only a pointer to one.
            ps.indexable = true;
            ps.elemType = base;
            ps.type = pointerTo(base);
        } else {
            ps.type = resolveScalarOnly(base, lineOf(p), "a function/method parameter");
        }
        return ps;
    }

    // `defaults` collects every scalar or scalar-array field's own
    // default value(s) (see classFieldDefaults_'s own comment) -
    // AST.h's StructMemberDecl has no slot for one (it's pure layout,
    // same as a C struct's own field), so this frontend tracks it
    // itself, separately, keyed by the instantiation's own mangled tag
    // once this field list is complete (see ensureStructInstantiated).
    void buildClassField(KParser::DeclarationContext *d, StructDecl &decl, std::vector<FieldDefault> &defaults) {
        Type base = resolveType(d->type());
        for (auto *initD : d->initDeclarator()) {
            auto *decr = initD->declarator();
            StructMemberDecl m;
            m.name = decr->Identifier()->getText();
            m.line = lineOf(decr);
            if (decr->LBRACK()) {
                if (!decr->IntLiteral()) err(m.line, srcPath_, "a class field array needs an explicit size");
                long size = parseIntLiteral(decr->IntLiteral()->getText());
                if (size <= 0) err(m.line, srcPath_, "an array size must be a positive integer");
                m.type = base;
                m.arraySize = static_cast<int>(size);
                if (base.base == BaseType::Struct) {
                    // An array of a class type still has no default-value
                    // syntax (no array-of-struct literal), so it's exempt
                    // from needing one, same as a top-level array of a
                    // class type.
                    if (initD->initializer()) err(m.line, srcPath_, "a class field array of a class type can't have an initializer");
                } else {
                    // A scalar array field needs an initializer too - same
                    // rule, and same reasoning, as a scalar field's own
                    // (see the scalar branch below): every element becomes
                    // its own default, applied with 'name.field[i] = ...;'
                    // right alongside a scalar field's 'name.field = ...;'.
                    if (!initD->initializer()) {
                        err(m.line, srcPath_,
                            "'" + m.name + "' needs an initializer - every array class field in K needs one (e.g. '" +
                                mangleType(base) + " " + m.name + "[" + std::to_string(size) + "] = [" +
                                std::string(size > 1 ? "0, ..." : "0") + "];'), which doubles as its default value "
                                "whenever a local of this class (or an element of a local array of it) is declared");
                    }
                    auto *ai = initD->initializer()->arrayInit();
                    if (!ai) err(m.line, srcPath_, "'" + m.name + "' needs an array initializer ('[v0, v1, ...]'), not a plain expression");
                    FieldDefault fd;
                    fd.name = m.name;
                    fd.isArray = true;
                    for (auto &el : evalArrayInit(ai, static_cast<int>(size), m.name, m.line)) fd.values.push_back(el.value);
                    defaults.push_back(std::move(fd));
                }
            } else if (base.base == BaseType::Struct) {
                // A nested class-typed field (ordinary composition) - no
                // literal syntax for a class value either, same exemption
                // as a bare class-typed local.
                if (initD->initializer()) err(m.line, srcPath_, "a class-typed field can't have an initializer");
                m.type = base;
                m.arraySize = 0;
            } else {
                if (!initD->initializer()) {
                    err(m.line, srcPath_,
                        "'" + m.name + "' needs an initializer - every scalar class field in K needs one (e.g. '" +
                            mangleType(base) + " " + m.name + " = 0;'), which doubles as its default value whenever a "
                            "local of this class (or an element of a local array of it) is declared");
                }
                auto *scalarExpr = initD->initializer()->assignExpr();
                if (!scalarExpr) err(m.line, srcPath_, "'" + m.name + "' isn't an array - it can't have an array initializer");
                FieldDefault fd;
                fd.name = m.name;
                fd.isArray = false;
                fd.values.push_back(evalConstInt(scalarExpr));
                defaults.push_back(std::move(fd));
                m.type = base;
                m.arraySize = 0;
            }
            decl.members.push_back(std::move(m));
        }
    }

    // Builds `className<argTypes...>`'s struct and every method's
    // signature (but not yet any method's body - see
    // PendingMethodWork's own comment), memoized by mangled tag so a
    // given instantiation is only ever built once no matter how many
    // times it's named.
    Type ensureStructInstantiated(const std::string &className, std::vector<Type> argTypes, int line) {
        auto tplIt = classTemplates_.find(className);
        if (tplIt == classTemplates_.end()) err(line, srcPath_, "unknown type '" + className + "'");
        KClassTemplate &tpl = tplIt->second;
        if (argTypes.size() != tpl.typeParams.size()) {
            err(line, srcPath_,
                "'" + className + "' needs " + std::to_string(tpl.typeParams.size()) + " type argument(s), got " +
                    std::to_string(argTypes.size()));
        }
        std::string tag = mangleInstantiation(className, argTypes);
        Type result{BaseType::Struct};
        result.structTag = tag;
        if (instantiatedTags_.count(tag)) return result;
        instantiatedTags_.insert(tag);

        std::map<std::string, Type> env;
        for (size_t i = 0; i < tpl.typeParams.size(); i++) env[tpl.typeParams[i]] = argTypes[i];

        auto savedEnv = typeParamEnv_;
        typeParamEnv_ = env;

        StructDecl decl;
        decl.tag = tag;
        decl.line = tpl.line;
        decl.sourceFile = srcPath_;
        std::map<std::string, FuncSig> methodSigs;
        std::vector<KParser::FunctionDefContext *> methodCtxs;
        std::vector<FieldDefault> fieldDefaults;
        for (auto *member : tpl.ctx->classMember()) {
            if (auto *fdctx = member->functionDef()) {
                std::string mname = fdctx->Identifier()->getText();
                if (methodSigs.count(mname)) {
                    err(lineOf(fdctx), srcPath_, "redefinition of method '" + mname + "' in class '" + className + "'");
                }
                methodSigs[mname] = buildFunctionSigCommon(fdctx);
                methodCtxs.push_back(fdctx);
            } else if (auto *d = member->declaration()) {
                buildClassField(d, decl, fieldDefaults);
            }
        }
        typeParamEnv_ = savedEnv;

        structDefs_[tag] = decl;
        combined_.structs.push_back(decl);
        classMethodSigs_[tag] = std::move(methodSigs);
        classFieldDefaults_[tag] = std::move(fieldDefaults);
        pendingMethodWork_.push_back(PendingMethodWork{tag, std::move(env), std::move(methodCtxs)});
        return result;
    }

    void drainPendingMethods() {
        while (!pendingMethodWork_.empty()) {
            PendingMethodWork w = std::move(pendingMethodWork_.back());
            pendingMethodWork_.pop_back();
            auto savedEnv = typeParamEnv_;
            std::string savedTag = currentClassTag_;
            typeParamEnv_ = w.env;
            currentClassTag_ = w.tag;
            for (auto *fdctx : w.methodCtxs) lowerMethodBody(w.tag, fdctx);
            typeParamEnv_ = savedEnv;
            currentClassTag_ = savedTag;
        }
    }

    void lowerMethodBody(const std::string &tag, KParser::FunctionDefContext *fd) {
        std::string methodName = fd->Identifier()->getText();
        FuncSig &sig = classMethodSigs_[tag][methodName];

        FunctionDecl fn;
        fn.name = tag + "__" + methodName;
        fn.sourceFile = srcPath_;
        fn.line = lineOf(fd);
        fn.isVoid = sig.isVoid;
        if (!sig.isVoid) fn.returnType = sig.returnType;

        Type thisType{BaseType::Struct, false, 1};
        thisType.structTag = tag;
        Param thisParam;
        thisParam.name = "this";
        thisParam.type = thisType;
        fn.params.push_back(thisParam);
        for (auto &ps : sig.params) {
            Param p;
            p.name = ps.name;
            p.type = ps.type;
            fn.params.push_back(p);
        }

        scopes_.clear();
        pushScope();
        declareLocal("this", VarInfo{thisType, false, {}}, fn.line);
        for (auto &ps : sig.params) {
            VarInfo vi = ps.indexable ? VarInfo{ps.elemType, true, ps.elemType} : VarInfo{ps.type, false, {}};
            declareLocal(ps.name, vi, fn.line);
        }

        bool savedVoid = currentIsVoid_;
        Type savedRet = currentReturnType_;
        currentIsVoid_ = sig.isVoid;
        currentReturnType_ = sig.returnType;

        fn.body = lowerBlock(fd->block());

        currentIsVoid_ = savedVoid;
        currentReturnType_ = savedRet;
        popScope();

        combined_.functions.push_back(std::move(fn));
    }

    // K is fully OO - the only way to run anything is a method, so the
    // program's one real entry point (the free function literally named
    // 'main', which every Codegen looks for by that exact name - see
    // IRBuilder.cpp's own "no 'main' function defined" check) can't be
    // a method itself; it's synthesized here as a tiny wrapper around
    // the entry *method*, 'Application.main()': build an 'Application'
    // instance (its own field defaults applied, exactly like any other
    // local of a class type - see defaultInitStmtsForVar), call
    // 'Application__main' on it, and hand back whatever it returns (or
    // nothing, if it's void).
    void buildEntryPoint() {
        KClassTemplate &tpl = classTemplates_.at("Application");
        int line = tpl.line;
        if (!tpl.typeParams.empty()) {
            err(line, srcPath_, "'Application' can't be generic - it's the program's entry point, so nothing ever supplies its type argument(s)");
        }

        ensureStructInstantiated("Application", {}, line);
        drainPendingMethods();

        auto sigsIt = classMethodSigs_.find("Application");
        auto mIt = sigsIt == classMethodSigs_.end() ? std::map<std::string, FuncSig>::iterator{} : sigsIt->second.find("main");
        if (sigsIt == classMethodSigs_.end() || mIt == sigsIt->second.end()) {
            err(line, srcPath_, "class 'Application' needs a 'main' method - it's the program's entry point");
        }
        FuncSig &sig = mIt->second;
        if (!sig.params.empty()) {
            err(line, srcPath_, "'Application.main' must take no parameters - it's the program's entry point, so nothing is ever there to pass it any");
        }

        FunctionDecl fn;
        fn.name = "main";
        fn.sourceFile = srcPath_;
        fn.line = line;
        fn.isVoid = sig.isVoid;
        if (!sig.isVoid) fn.returnType = sig.returnType;

        const std::string appVar = "__app";
        std::vector<StmtPtr> body;

        auto decl = std::make_unique<Stmt>();
        decl->kind = StmtKind::LocalDecl;
        decl->declName = appVar;
        decl->line = line;
        decl->type = Type{BaseType::Struct};
        decl->type.structTag = "Application";
        body.push_back(std::move(decl));
        for (auto &st : defaultInitStmtsForVar(appVar, "Application", line)) body.push_back(std::move(st));

        auto call = std::make_unique<Expr>();
        call->kind = ExprKind::Call;
        call->line = line;
        call->name = "Application__main";
        call->args.push_back(makeUnary("&", makeVar(appVar, line), line));

        if (sig.isVoid) {
            body.push_back(makeExprStmt(std::move(call), line));
            auto ret = std::make_unique<Stmt>();
            ret->kind = StmtKind::Return;
            ret->line = line;
            body.push_back(std::move(ret));
        } else {
            auto ret = std::make_unique<Stmt>();
            ret->kind = StmtKind::Return;
            ret->line = line;
            ret->initOrReturnOrExpr = std::move(call);
            body.push_back(std::move(ret));
        }

        fn.body = makeBlock(std::move(body), line);
        combined_.functions.push_back(std::move(fn));
    }

    // --- Global/local declarations ------------------------------------------

    // Every element of a `[v0, v1, ...]` array initializer has to be a
    // compile-time constant - see evalConstInt's own comment - same as
    // a plain scalar global's initializer already is; `declaredSize`
    // (the declarator's own IntLiteral) and the element count must
    // match exactly, there's no partial-initializer padding. The fill
    // shorthand (`[v*]`, exactly one value) instead repeats that one
    // value across all `declaredSize` elements - most useful for an
    // all-zero buffer, where writing the size out twice (once in the
    // declarator, once as an N-element list) would otherwise invite
    // the two drifting apart.
    std::vector<ArrayInitElem> evalArrayInit(KParser::ArrayInitContext *ai, int declaredSize, const std::string &name,
                                              int line) {
        auto elems = ai->assignExpr();
        if (ai->STAR()) {
            long v = evalConstInt(elems[0]);
            std::vector<ArrayInitElem> out(declaredSize);
            for (auto &el : out) el.value = v;
            return out;
        }
        if (static_cast<int>(elems.size()) != declaredSize) {
            err(line, srcPath_,
                "'" + name + "' is declared with size " + std::to_string(declaredSize) + " but its initializer has " +
                    std::to_string(elems.size()) + " element(s)");
        }
        std::vector<ArrayInitElem> out;
        out.reserve(elems.size());
        for (auto *e : elems) {
            ArrayInitElem el;
            el.value = evalConstInt(e);
            out.push_back(el);
        }
        return out;
    }

    // Field defaults are the only thing standing in for a constructor
    // (see buildClassField's own comment) - applied right after a
    // local's own LocalDecl, as an ordinary 'name.field = value;' per
    // scalar field with one, or 'name.field[i] = value_i;' per element
    // for an array field with one. `makeBase` builds the receiver
    // expression fresh for every statement (a unique_ptr can't be
    // shared across more than one), so defaultInitStmtsForVar/
    // defaultInitStmtsForArrayElem below just supply their own.
    std::vector<StmtPtr> fieldDefaultStmtsFromBase(const std::function<ExprPtr()> &makeBase, const std::string &tag,
                                                    int line) {
        std::vector<StmtPtr> out;
        auto it = classFieldDefaults_.find(tag);
        if (it == classFieldDefaults_.end()) return out;
        for (auto &fd : it->second) {
            if (!fd.isArray) {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::MemberAssign;
                e->line = line;
                e->lhs = makeBase();
                e->viaPointer = false;
                e->name = fd.name;
                e->rhs = makeIntLit(fd.values[0], line);
                out.push_back(makeExprStmt(std::move(e), line));
            } else {
                for (size_t k = 0; k < fd.values.size(); k++) {
                    auto e = std::make_unique<Expr>();
                    e->kind = ExprKind::MemberAssign;
                    e->line = line;
                    e->lhs = makeBase();
                    e->viaPointer = false;
                    e->name = fd.name;
                    e->memberIndex = makeIntLit(static_cast<long>(k), line);
                    e->rhs = makeIntLit(fd.values[k], line);
                    out.push_back(makeExprStmt(std::move(e), line));
                }
            }
        }
        return out;
    }

    std::vector<StmtPtr> defaultInitStmtsForVar(const std::string &varName, const std::string &tag, int line) {
        return fieldDefaultStmtsFromBase([&]() { return makeVar(varName, line); }, tag, line);
    }

    // Same, for one element of a local array of a class type -
    // 'name[index].field = value;' - the array's own size is always a
    // compile-time constant, so a caller unrolls this once per index
    // rather than needing a real loop (K has none).
    std::vector<StmtPtr> defaultInitStmtsForArrayElem(const std::string &varName, long index, const std::string &tag,
                                                       int line) {
        return fieldDefaultStmtsFromBase(
            [&]() {
                auto idx = std::make_unique<Expr>();
                idx->kind = ExprKind::Index;
                idx->line = line;
                idx->name = varName;
                idx->lhs = makeIntLit(index, line);
                return idx;
            },
            tag, line);
    }

    std::vector<StmtPtr> lowerLocalDeclaration(KParser::DeclarationContext *d) {
        Type base = resolveType(d->type());
        std::vector<StmtPtr> out;
        for (auto *initD : d->initDeclarator()) {
            auto *decr = initD->declarator();
            std::string name = decr->Identifier()->getText();
            int line = lineOf(decr);

            auto s = std::make_unique<Stmt>();
            s->kind = StmtKind::LocalDecl;
            s->declName = name;
            s->line = line;
            // Field defaults (see buildClassField/classFieldDefaults_)
            // apply to a local of a class type - unrolled once per index
            // for a local array of one, since K has no loop to apply them
            // with a real one - but only once the LocalDecl itself has
            // been pushed below; collected here, appended after.
            std::vector<StmtPtr> fieldDefaultStmts;
            if (decr->LBRACK()) {
                if (!decr->IntLiteral()) err(line, srcPath_, "a local array needs an explicit size");
                long size = parseIntLiteral(decr->IntLiteral()->getText());
                if (size <= 0) err(line, srcPath_, "an array size must be a positive integer");
                s->type = base;
                s->arraySize = static_cast<int>(size);
                // Same exemption as the global array case above - an array
                // of a class type has no literal to initialize an element
                // with.
                if (base.base == BaseType::Struct) {
                    if (initD->initializer()) err(line, srcPath_, "an array of a class type can't have an initializer");
                    for (long i = 0; i < size; i++) {
                        for (auto &st : defaultInitStmtsForArrayElem(name, i, base.structTag, line)) {
                            fieldDefaultStmts.push_back(std::move(st));
                        }
                    }
                } else {
                    if (!initD->initializer()) {
                        err(line, srcPath_,
                            "'" + name + "' needs an initializer - every array declaration in K needs one (e.g. '= [" +
                                std::string(size > 1 ? "0, ..." : "0") + "];')");
                    }
                    auto *ai = initD->initializer()->arrayInit();
                    if (!ai) {
                        err(line, srcPath_, "'" + name + "' needs an array initializer ('[v0, v1, ...]'), not a plain expression");
                    }
                    s->arrayInit = evalArrayInit(ai, static_cast<int>(size), name, line);
                }
                declareLocal(name, VarInfo{base, true, base, static_cast<int>(size)}, line);
            } else {
                s->type = base;
                if (base.base == BaseType::Struct) {
                    if (initD->initializer()) err(line, srcPath_, "a class-typed local can't have an initializer");
                    fieldDefaultStmts = defaultInitStmtsForVar(name, base.structTag, line);
                } else {
                    if (!initD->initializer()) {
                        err(line, srcPath_,
                            "'" + name + "' needs an initializer - every scalar variable declaration in K needs one (e.g. '" +
                                mangleType(base) + " " + name + " = 0;')");
                    }
                    auto *scalarExpr = initD->initializer()->assignExpr();
                    if (!scalarExpr) err(line, srcPath_, "'" + name + "' isn't an array - it can't have an array initializer");
                    s->initOrReturnOrExpr = lowerAssignExpr(scalarExpr);
                }
                declareLocal(name, VarInfo{base, false, {}}, line);
            }
            out.push_back(std::move(s));
            for (auto &st : fieldDefaultStmts) out.push_back(std::move(st));
        }
        return out;
    }

    // --- Compile-time constants (array/global initializers, class field defaults) ---

    long evalConstInt(KParser::AssignExprContext *ctx) {
        int line = lineOf(ctx);
        auto *pt = dynamic_cast<KParser::PlainTernaryContext *>(ctx);
        if (!pt) err(line, srcPath_, "an initializer here must be a compile-time constant, not an assignment");
        return evalConstIntTernary(pt->ternary());
    }

    long evalConstIntTernary(KParser::TernaryContext *t) {
        int line = lineOf(t);
        if (t->QUESTION()) err(line, srcPath_, "an initializer here must be a compile-time constant, not a conditional expression");
        return evalConstIntBinary(t->binary());
    }

    long evalConstIntBinary(KParser::BinaryContext *b) {
        int line = lineOf(b);
        auto *ub = dynamic_cast<KParser::UnaryBinaryContext *>(b);
        if (!ub) err(line, srcPath_, "an initializer here must be a compile-time constant, not an expression");
        return evalConstIntUnary(ub->unary());
    }

    long evalConstIntUnary(KParser::UnaryContext *u) {
        int line = lineOf(u);
        if (auto *op = dynamic_cast<KParser::UnaryOpContext *>(u)) {
            std::string o = op->op->getText();
            if (o == "++" || o == "--") err(line, srcPath_, "'" + o + "' isn't valid in a compile-time constant");
            long v = evalConstIntUnary(op->unary());
            if (o == "-") return -v;
            if (o == "+") return v;
            if (o == "!") return !v;
            return ~v;  // '~'
        }
        auto *pu = dynamic_cast<KParser::PostfixUnaryContext *>(u);
        if (!pu) err(line, srcPath_, "an initializer here must be a compile-time constant");
        auto *post = pu->postfix();
        if (!post->postfixOp().empty()) err(line, srcPath_, "an initializer here must be a plain integer constant");
        auto *il = dynamic_cast<KParser::IntLitExprContext *>(post->primary());
        if (!il) err(line, srcPath_, "an initializer here must be a plain integer constant");
        return parseIntLiteral(il->IntLiteral()->getText());
    }

    // --- Statements ----------------------------------------------------------

    StmtPtr lowerBlock(KParser::BlockContext *b) {
        pushScope();
        std::vector<StmtPtr> stmts;
        for (auto *bi : b->blockItem()) {
            if (auto *d = bi->declaration()) {
                for (auto &s : lowerLocalDeclaration(d)) stmts.push_back(std::move(s));
            } else {
                stmts.push_back(lowerStatement(bi->statement()));
            }
        }
        popScope();
        return makeBlock(std::move(stmts), lineOf(b));
    }

    StmtPtr lowerStatement(KParser::StatementContext *s) {
        int line = lineOf(s);
        if (auto *b = dynamic_cast<KParser::BlockStatementContext *>(s)) return lowerBlock(b->block());
        if (auto *i = dynamic_cast<KParser::IfStatementContext *>(s)) return lowerIf(i->ifStmt());
        if (auto *f = dynamic_cast<KParser::ForeachStatementContext *>(s)) return lowerForeach(f->foreachStmt());
        if (auto *r = dynamic_cast<KParser::ReturnStatementContext *>(s)) return lowerReturn(r, line);
        if (auto *a = dynamic_cast<KParser::AsmStatementContext *>(s)) return lowerAsm(a, line);
        if (auto *e = dynamic_cast<KParser::ExprStatementContext *>(s)) return lowerExprStatement(e, line);
        err(line, srcPath_, "internal: unhandled K statement alternative");
    }

    // `asm { ... }` is a raw-text escape hatch, same mechanism the C
    // frontend's own `asm { }` uses (see docs/k-language.md's "Inline
    // asm", which just points at docs/language.md's own section - the
    // rules are identical): the text between the braces is emitted
    // into the generated assembly exactly as written, with no attempt
    // by rcc to understand it, and checked eagerly against the shared
    // rccasm grammar here so a typo is reported at its own K source
    // line (see AsmCheck.h) instead of surfacing later as an opaque
    // backend exception.
    StmtPtr lowerAsm(KParser::AsmStatementContext *c, int line) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Asm;
        s->line = line;
        if (c->text) s->asmText = c->text->getText();
        checkAsmSyntax(s->asmText, c->text ? static_cast<int>(c->text->getLine()) : line);
        return s;
    }

    // `foreach (T x : arr) BODY` is the only loop K has (see
    // docs/k-language.md's "foreach") - sugar over a plain index-counted
    // `while`, the same desugaring the C frontend's own `for` does in
    // BuildAst.cpp:
    //   { int32 __foreach_i = 0; while (__foreach_i < N) {
    //       T x = arr[__foreach_i]; BODY
    //     } }
    // (incrementing `__foreach_i` lives in While::postStmt, not inside
    // the loop body itself, so it still runs even if a future `continue`
    // statement is added.) Only legal over a real local array - an array
    // *parameter* is a bare pointer with no compile-time length
    // (VarInfo::arrayLen stays 0), so there's nothing to count to.
    StmtPtr lowerForeach(KParser::ForeachStmtContext *c) {
        int line = lineOf(c);
        Type elemType = resolveType(c->type());
        std::string varName = c->Identifier(0)->getText();
        std::string arrName = c->Identifier(1)->getText();

        const VarInfo *arrInfo = lookupVar(arrName);
        if (!arrInfo || !arrInfo->indexable) {
            err(line, srcPath_, "'" + arrName + "' isn't an array - 'foreach' needs a real array");
        }
        if (arrInfo->arrayLen <= 0) {
            err(line, srcPath_,
                "'" + arrName + "' has no compile-time-known length - 'foreach' can't iterate an array parameter");
        }
        int len = arrInfo->arrayLen;

        std::string idxName = "__foreach_i";
        pushScope();
        declareLocal(idxName, VarInfo{Type{BaseType::Int}, false, {}, 0}, line);

        auto idxDecl = std::make_unique<Stmt>();
        idxDecl->kind = StmtKind::LocalDecl;
        idxDecl->declName = idxName;
        idxDecl->line = line;
        idxDecl->type = Type{BaseType::Int};
        idxDecl->initOrReturnOrExpr = makeIntLit(0, line);

        auto whileStmt = std::make_unique<Stmt>();
        whileStmt->kind = StmtKind::While;
        whileStmt->line = line;
        auto cond = std::make_unique<Expr>();
        cond->kind = ExprKind::Binary;
        cond->line = line;
        cond->op = "<";
        cond->lhs = makeVar(idxName, line);
        cond->rhs = makeIntLit(len, line);
        whileStmt->cond = std::move(cond);

        pushScope();
        declareLocal(varName, VarInfo{elemType, false, {}, 0}, line);

        auto elemDecl = std::make_unique<Stmt>();
        elemDecl->kind = StmtKind::LocalDecl;
        elemDecl->declName = varName;
        elemDecl->line = line;
        elemDecl->type = elemType;
        auto elem = std::make_unique<Expr>();
        elem->kind = ExprKind::Index;
        elem->line = line;
        elem->name = arrName;
        elem->lhs = makeVar(idxName, line);
        elemDecl->initOrReturnOrExpr = std::move(elem);

        std::vector<StmtPtr> bodyStmts;
        bodyStmts.push_back(std::move(elemDecl));
        bodyStmts.push_back(lowerStatement(c->statement()));
        popScope();
        whileStmt->loopBody = makeBlock(std::move(bodyStmts), line);

        auto incVal = std::make_unique<Expr>();
        incVal->kind = ExprKind::Binary;
        incVal->line = line;
        incVal->op = "+";
        incVal->lhs = makeVar(idxName, line);
        incVal->rhs = makeIntLit(1, line);
        auto inc = std::make_unique<Expr>();
        inc->kind = ExprKind::Assign;
        inc->line = line;
        inc->name = idxName;
        inc->rhs = std::move(incVal);
        whileStmt->postStmt = makeExprStmt(std::move(inc), line);

        std::vector<StmtPtr> outer;
        outer.push_back(std::move(idxDecl));
        outer.push_back(std::move(whileStmt));
        popScope();
        return makeBlock(std::move(outer), line);
    }

    // Wraps `stmt` behind any comma-expression side effects a condition/
    // return value needed to evaluate first (see lowerExprMulti) - a
    // Block around [side effects..., stmt] is semantically identical to
    // evaluating them inline, since neither declares a name `stmt` needs
    // to see.
    StmtPtr wrapWithSideEffects(std::vector<ExprPtr> sideEffects, StmtPtr stmt, int line) {
        if (sideEffects.empty()) return stmt;
        std::vector<StmtPtr> wrap;
        for (auto &e : sideEffects) wrap.push_back(makeExprStmt(std::move(e), line));
        wrap.push_back(std::move(stmt));
        return makeBlock(std::move(wrap), line);
    }

    StmtPtr lowerIf(KParser::IfStmtContext *c) {
        int line = lineOf(c);
        auto [sideEffects, cond] = lowerExprMulti(c->expr());
        auto st = std::make_unique<Stmt>();
        st->kind = StmtKind::If;
        st->line = line;
        st->cond = std::move(cond);
        st->thenStmt = lowerStatement(c->statement(0));
        if (c->ELSE_KW()) st->elseStmt = lowerStatement(c->statement(1));
        return wrapWithSideEffects(std::move(sideEffects), std::move(st), line);
    }

    StmtPtr lowerReturn(KParser::ReturnStatementContext *c, int line) {
        if (!c->expr()) {
            if (!currentIsVoid_) err(line, srcPath_, "a non-void function/method must return a value");
            auto st = std::make_unique<Stmt>();
            st->kind = StmtKind::Return;
            st->line = line;
            return st;
        }
        if (currentIsVoid_) err(line, srcPath_, "a void function/method can't return a value");
        auto [sideEffects, val] = lowerExprMulti(c->expr());
        auto ret = std::make_unique<Stmt>();
        ret->kind = StmtKind::Return;
        ret->line = line;
        ret->initOrReturnOrExpr = std::move(val);
        return wrapWithSideEffects(std::move(sideEffects), std::move(ret), line);
    }

    StmtPtr lowerExprStatement(KParser::ExprStatementContext *c, int line) {
        if (!c->expr()) return makeEmpty(line);
        std::vector<StmtPtr> stmts;
        for (auto *ae : c->expr()->assignExpr()) stmts.push_back(makeExprStmt(lowerAssignExpr(ae), line));
        if (stmts.size() == 1) return std::move(stmts[0]);
        return makeBlock(std::move(stmts), line);
    }

    // --- Expressions -----------------------------------------------------

    // `expr`'s own comma form (`a, b, c`), at one of the two places this
    // frontend can actually honor the discarded-but-evaluated earlier
    // operands' side effects (an `if` condition or a `return` value) -
    // see wrapWithSideEffects. Everywhere else `expr` appears nested
    // inside another expression (a parenthesized primary, a ternary's
    // then-branch, an index's subscript) there's no AST node to hold a
    // mid-expression sequence point, so lowerExprSingleTyped is used
    // instead and a real comma there is rejected.
    std::pair<std::vector<ExprPtr>, ExprPtr> lowerExprMulti(KParser::ExprContext *ctx) {
        auto all = ctx->assignExpr();
        std::vector<ExprPtr> side;
        for (size_t i = 0; i + 1 < all.size(); i++) side.push_back(lowerAssignExpr(all[i]));
        ExprPtr val = lowerAssignExpr(all.back());
        return {std::move(side), std::move(val)};
    }

    Typed lowerExprSingleTyped(KParser::ExprContext *ctx) {
        auto all = ctx->assignExpr();
        if (all.size() != 1) err(lineOf(ctx), srcPath_, "a comma expression isn't supported here");
        return lowerAssignExprTyped(all[0]);
    }

    ExprPtr lowerAssignExpr(KParser::AssignExprContext *ctx) { return lowerAssignExprTyped(ctx).expr; }

    Typed lowerAssignExprTyped(KParser::AssignExprContext *ctx) {
        if (auto *a = dynamic_cast<KParser::AssignContext *>(ctx)) return lowerAssignOp(a);
        auto *pt = dynamic_cast<KParser::PlainTernaryContext *>(ctx);
        return lowerTernary(pt->ternary());
    }

    Typed lowerAssignOp(KParser::AssignContext *ctx) {
        int line = lineOf(ctx);
        auto *pu = dynamic_cast<KParser::PostfixUnaryContext *>(ctx->unary());
        if (!pu) err(line, srcPath_, "the left side of an assignment must be a plain variable, array element, or field");
        Chain target = lowerPostfixChain(pu->postfix());
        Type targetType = target.type;
        if (targetType.base == BaseType::Struct) {
            err(line, srcPath_, "can't assign to a class value as a whole - assign to its fields instead");
        }
        Typed rhs = lowerAssignExprTyped(ctx->assignExpr());
        std::string opText = ctx->assignOp()->getText();
        ExprPtr result;
        if (opText == "=") {
            result = chainToAssign(std::move(target), std::move(rhs.expr), line);
        } else {
            std::string op = opText.substr(0, opText.size() - 1);  // strip trailing '='
            result = chainToCompoundAssign(std::move(target), op, std::move(rhs.expr), /*yieldOld=*/false, line);
        }
        return {std::move(result), targetType};
    }

    Typed lowerTernary(KParser::TernaryContext *ctx) {
        Typed cond = lowerBinary(ctx->binary());
        if (!ctx->QUESTION()) return cond;
        int line = lineOf(ctx);
        Typed thenSide = lowerExprSingleTyped(ctx->expr());
        Typed elseSide = lowerTernary(ctx->ternary());
        if (thenSide.type.base == BaseType::Struct || elseSide.type.base == BaseType::Struct) {
            err(line, srcPath_, "a ternary can't yield a class value");
        }
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Ternary;
        e->line = line;
        e->lhs = std::move(cond.expr);
        e->rhs = std::move(thenSide.expr);
        e->elseExpr = std::move(elseSide.expr);
        return {std::move(e), commonType(thenSide.type, elseSide.type)};
    }

    Typed lowerBinary(KParser::BinaryContext *ctx) {
        if (auto *u = dynamic_cast<KParser::UnaryBinaryContext *>(ctx)) return lowerUnary(u->unary());

        std::string op;
        KParser::BinaryContext *lc = nullptr, *rc = nullptr;
        if (auto *c = dynamic_cast<KParser::MulDivModContext *>(ctx)) {
            op = c->op->getText();
            lc = c->binary(0);
            rc = c->binary(1);
        } else if (auto *c = dynamic_cast<KParser::AddSubContext *>(ctx)) {
            op = c->op->getText();
            lc = c->binary(0);
            rc = c->binary(1);
        } else if (auto *c = dynamic_cast<KParser::RelationalContext *>(ctx)) {
            op = c->op->getText();
            lc = c->binary(0);
            rc = c->binary(1);
        } else if (auto *c = dynamic_cast<KParser::EqualityContext *>(ctx)) {
            op = c->op->getText();
            lc = c->binary(0);
            rc = c->binary(1);
        } else if (auto *c = dynamic_cast<KParser::LogicalAndContext *>(ctx)) {
            op = "&&";
            lc = c->binary(0);
            rc = c->binary(1);
        } else if (auto *c = dynamic_cast<KParser::LogicalOrContext *>(ctx)) {
            op = "||";
            lc = c->binary(0);
            rc = c->binary(1);
        } else {
            err(lineOf(ctx), srcPath_, "internal: unhandled K binary alternative");
        }

        int line = lineOf(ctx);
        Typed l = lowerBinary(lc);
        Typed r = lowerBinary(rc);
        if (l.type.base == BaseType::Struct || r.type.base == BaseType::Struct) {
            err(line, srcPath_, "operator '" + op + "' can't operate on a class value");
        }
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Binary;
        e->line = line;
        e->op = op;
        e->lhs = std::move(l.expr);
        e->rhs = std::move(r.expr);
        bool logical = op == "&&" || op == "||" || op == "<" || op == ">" || op == "<=" || op == ">=" || op == "==" ||
                       op == "!=";
        Type rt = logical ? Type{BaseType::Int} : commonType(l.type, r.type);
        return {std::move(e), rt};
    }

    Typed lowerUnary(KParser::UnaryContext *ctx) {
        int line = lineOf(ctx);
        if (auto *u = dynamic_cast<KParser::UnaryOpContext *>(ctx)) {
            std::string op = u->op->getText();
            if (op == "++" || op == "--") return lowerPrefixIncDec(u->unary(), op == "++", line);
            Typed inner = lowerUnary(u->unary());
            if (inner.type.base == BaseType::Struct) err(line, srcPath_, "unary '" + op + "' can't operate on a class value");
            auto e = std::make_unique<Expr>();
            e->kind = ExprKind::Unary;
            e->line = line;
            e->op = op;
            e->rhs = std::move(inner.expr);
            Type rt = (op == "!") ? Type{BaseType::Int} : inner.type;
            return {std::move(e), rt};
        }
        if (auto *s = dynamic_cast<KParser::SizeofTypeExprContext *>(ctx)) {
            Type t = resolveTypeSpec(s->typeName()->typeSpec());
            auto e = std::make_unique<Expr>();
            e->kind = ExprKind::Sizeof;
            e->line = line;
            e->sizeofIsType = true;
            e->type = t;
            return {std::move(e), Type{BaseType::Int}};
        }
        if (auto *s = dynamic_cast<KParser::SizeofExprExprContext *>(ctx)) {
            Typed inner = lowerUnary(s->unary());
            auto e = std::make_unique<Expr>();
            e->kind = ExprKind::Sizeof;
            e->line = line;
            e->sizeofIsType = false;
            e->rhs = std::move(inner.expr);
            return {std::move(e), Type{BaseType::Int}};
        }
        if (auto *c = dynamic_cast<KParser::CastExprContext *>(ctx)) {
            Type target = resolveTypeSpec(c->typeName()->typeSpec());
            Typed inner = lowerUnary(c->unary());
            if (inner.type.base == BaseType::Struct) err(line, srcPath_, "can't cast a class value");
            auto e = std::make_unique<Expr>();
            e->kind = ExprKind::Cast;
            e->line = line;
            e->type = target;
            e->rhs = std::move(inner.expr);
            return {std::move(e), target};
        }
        auto *pu = dynamic_cast<KParser::PostfixUnaryContext *>(ctx);
        Chain c = lowerPostfixChain(pu->postfix());
        Type t = c.type;
        return {chainToRead(std::move(c), lineOf(ctx)), t};
    }

    Typed lowerPrefixIncDec(KParser::UnaryContext *innerUnary, bool isInc, int line) {
        auto *pu = dynamic_cast<KParser::PostfixUnaryContext *>(innerUnary);
        if (!pu) {
            err(line, srcPath_,
                std::string("'") + (isInc ? "++" : "--") + "' needs a plain variable, array element, or field, not a general expression");
        }
        Chain target = lowerPostfixChain(pu->postfix());
        Type t = target.type;
        if (t.base == BaseType::Struct) err(line, srcPath_, std::string("'") + (isInc ? "++" : "--") + "' can't apply to a class value");
        ExprPtr e = chainToCompoundAssign(std::move(target), isInc ? "+" : "-", makeIntLit(1, line), /*yieldOld=*/false, line);
        return {std::move(e), t};
    }

    // --- Postfix chains: the core of member/method/array lowering --------

    // Materializes a Chain's current value as an ordinary read expression.
    ExprPtr chainToRead(Chain c, int line) {
        switch (c.kind) {
            case Chain::PlainVar: return makeVar(c.varName, line);
            case Chain::ArrayElem: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::Index;
                e->line = line;
                e->name = c.varName;
                e->lhs = std::move(c.indexExpr);
                return e;
            }
            case Chain::Member: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::MemberAccess;
                e->line = line;
                e->lhs = std::move(c.memberBase);
                e->viaPointer = c.memberBaseViaPointer;
                e->name = c.memberField;
                if (c.memberIdx) e->memberIndex = std::move(c.memberIdx);
                return e;
            }
            case Chain::Value: return std::move(c.value);
        }
        err(line, srcPath_, "internal: unhandled Chain kind");
    }

    ExprPtr chainToAssign(Chain c, ExprPtr rhs, int line) {
        switch (c.kind) {
            case Chain::PlainVar: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::Assign;
                e->line = line;
                e->name = c.varName;
                e->rhs = std::move(rhs);
                return e;
            }
            case Chain::ArrayElem: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::Assign;
                e->line = line;
                e->name = c.varName;
                e->lhs = std::move(c.indexExpr);
                e->rhs = std::move(rhs);
                return e;
            }
            case Chain::Member: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::MemberAssign;
                e->line = line;
                e->lhs = std::move(c.memberBase);
                e->viaPointer = c.memberBaseViaPointer;
                e->name = c.memberField;
                if (c.memberIdx) e->memberIndex = std::move(c.memberIdx);
                e->rhs = std::move(rhs);
                return e;
            }
            case Chain::Value: err(line, srcPath_, "this isn't assignable");
        }
        err(line, srcPath_, "internal: unhandled Chain kind");
    }

    ExprPtr chainToCompoundAssign(Chain c, const std::string &op, ExprPtr rhs, bool yieldOld, int line) {
        switch (c.kind) {
            case Chain::PlainVar: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::CompoundAssign;
                e->line = line;
                e->name = c.varName;
                e->op = op;
                e->rhs = std::move(rhs);
                e->yieldOld = yieldOld;
                return e;
            }
            case Chain::ArrayElem: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::CompoundAssign;
                e->line = line;
                e->name = c.varName;
                e->lhs = std::move(c.indexExpr);
                e->op = op;
                e->rhs = std::move(rhs);
                e->yieldOld = yieldOld;
                return e;
            }
            case Chain::Member: {
                auto e = std::make_unique<Expr>();
                e->kind = ExprKind::CompoundMemberAssign;
                e->line = line;
                e->lhs = std::move(c.memberBase);
                e->viaPointer = c.memberBaseViaPointer;
                e->name = c.memberField;
                if (c.memberIdx) e->memberIndex = std::move(c.memberIdx);
                e->op = op;
                e->rhs = std::move(rhs);
                e->yieldOld = yieldOld;
                return e;
            }
            case Chain::Value: err(line, srcPath_, "this isn't assignable");
        }
        err(line, srcPath_, "internal: unhandled Chain kind");
    }

    Chain lowerPostfixChain(KParser::PostfixContext *ctx) {
        auto *prim = ctx->primary();
        auto ops = ctx->postfixOp();
        int line = lineOf(prim);
        Chain cur;
        size_t i = 0;

        if (auto *id = dynamic_cast<KParser::IdentExprContext *>(prim)) {
            std::string name = id->Identifier()->getText();
            if (i < ops.size() && dynamic_cast<KParser::CallOpContext *>(ops[i])) {
                // K has no free functions any more (see this file's own
                // header comment) - an unqualified call inside a method
                // is sugar for calling that method on 'this', same as an
                // explicit 'this.name(...)' would.
                if (currentClassTag_.empty()) err(line, srcPath_, "'" + name + "(...)' used outside a method - K has no free functions");
                Chain thisChain;
                thisChain.kind = Chain::PlainVar;
                thisChain.varName = "this";
                thisChain.type = Type{BaseType::Struct, false, 1};
                thisChain.type.structTag = currentClassTag_;
                cur = methodCallChain(std::move(thisChain), name, dynamic_cast<KParser::CallOpContext *>(ops[i]), line);
                i++;
            } else {
                const VarInfo *vi = lookupVar(name);
                if (!vi) err(line, srcPath_, "unknown identifier '" + name + "'");
                cur.kind = Chain::PlainVar;
                cur.varName = name;
                cur.isArrayVar = vi->indexable;
                cur.elemType = vi->elemType;
                cur.type = vi->indexable ? vi->elemType : vi->type;
            }
        } else if (dynamic_cast<KParser::ThisExprContext *>(prim)) {
            if (currentClassTag_.empty()) err(line, srcPath_, "'this' used outside a method");
            cur.kind = Chain::PlainVar;
            cur.varName = "this";
            cur.type = Type{BaseType::Struct, false, 1};
            cur.type.structTag = currentClassTag_;
        } else if (auto *il = dynamic_cast<KParser::IntLitExprContext *>(prim)) {
            cur.kind = Chain::Value;
            cur.value = makeIntLit(parseIntLiteral(il->IntLiteral()->getText()), line);
            cur.type = Type{BaseType::Int};
        } else {
            auto *pe = dynamic_cast<KParser::ParenExprContext *>(prim);
            Typed t = lowerExprSingleTyped(pe->expr());
            cur.kind = Chain::Value;
            cur.value = std::move(t.expr);
            cur.type = t.type;
        }

        for (; i < ops.size(); i++) {
            auto *op = ops[i];
            int opLine = lineOf(op);
            if (auto *idx = dynamic_cast<KParser::IndexOpContext *>(op)) {
                cur = applyIndex(std::move(cur), idx, opLine);
            } else if (auto *mem = dynamic_cast<KParser::MemberOpContext *>(op)) {
                std::string field = mem->Identifier()->getText();
                if (i + 1 < ops.size() && dynamic_cast<KParser::CallOpContext *>(ops[i + 1])) {
                    cur = methodCallChain(std::move(cur), field, dynamic_cast<KParser::CallOpContext *>(ops[i + 1]), opLine);
                    i++;
                } else if (i + 1 < ops.size() && dynamic_cast<KParser::IndexOpContext *>(ops[i + 1])) {
                    cur = applyMemberWithIndex(std::move(cur), field, dynamic_cast<KParser::IndexOpContext *>(ops[i + 1]), opLine);
                    i++;
                } else {
                    cur = applyMember(std::move(cur), field, opLine);
                }
            } else if (dynamic_cast<KParser::CallOpContext *>(op)) {
                err(opLine, srcPath_, "can't call this - K has no function pointers, so a call must follow a plain function name or a '.method'");
            } else if (dynamic_cast<KParser::PostIncOpContext *>(op)) {
                cur = applyPostIncDec(std::move(cur), true, opLine);
            } else if (dynamic_cast<KParser::PostDecOpContext *>(op)) {
                cur = applyPostIncDec(std::move(cur), false, opLine);
            }
        }
        return cur;
    }

    Chain applyIndex(Chain cur, KParser::IndexOpContext *idx, int line) {
        if (cur.kind != Chain::PlainVar || !cur.isArrayVar) {
            err(line, srcPath_, "'[...]' here needs a plain array variable - K only supports indexing a real array/array parameter directly");
        }
        Typed idxVal = lowerExprSingleTyped(idx->expr());
        Chain out;
        out.kind = Chain::ArrayElem;
        out.varName = cur.varName;
        out.indexExpr = std::move(idxVal.expr);
        out.type = cur.elemType;
        return out;
    }

    Chain applyMember(Chain cur, const std::string &field, int line) {
        if (cur.type.base != BaseType::Struct) err(line, srcPath_, "'." + field + "' needs a class value on its left");
        bool viaPointer = isPointer(cur.type);
        const StructMemberDecl *m = findField(cur.type.structTag, field);
        if (!m) err(line, srcPath_, "'" + cur.type.structTag + "' has no field '" + field + "'");
        if (m->arraySize > 0) err(line, srcPath_, "'" + field + "' is an array field - index it with '[...]'");
        ExprPtr baseExpr = chainToRead(std::move(cur), line);
        Chain out;
        out.kind = Chain::Member;
        out.memberBase = std::move(baseExpr);
        out.memberBaseViaPointer = viaPointer;
        out.memberField = field;
        out.type = m->type;
        return out;
    }

    Chain applyMemberWithIndex(Chain cur, const std::string &field, KParser::IndexOpContext *idxOp, int line) {
        if (cur.type.base != BaseType::Struct) err(line, srcPath_, "'." + field + "' needs a class value on its left");
        bool viaPointer = isPointer(cur.type);
        const StructMemberDecl *m = findField(cur.type.structTag, field);
        if (!m) err(line, srcPath_, "'" + cur.type.structTag + "' has no field '" + field + "'");
        if (m->arraySize == 0) err(line, srcPath_, "'" + field + "' isn't an array field");
        Typed idxVal = lowerExprSingleTyped(idxOp->expr());
        ExprPtr baseExpr = chainToRead(std::move(cur), line);
        Chain out;
        out.kind = Chain::Member;
        out.memberBase = std::move(baseExpr);
        out.memberBaseViaPointer = viaPointer;
        out.memberField = field;
        out.memberIdx = std::move(idxVal.expr);
        out.type = m->type;
        return out;
    }

    Chain applyPostIncDec(Chain cur, bool isInc, int line) {
        Type t = cur.type;
        if (t.base == BaseType::Struct) err(line, srcPath_, std::string("'") + (isInc ? "++" : "--") + "' can't apply to a class value");
        ExprPtr e = chainToCompoundAssign(std::move(cur), isInc ? "+" : "-", makeIntLit(1, line), /*yieldOld=*/true, line);
        Chain out;
        out.kind = Chain::Value;
        out.value = std::move(e);
        out.type = t;
        return out;
    }

    // A method call's receiver needs its own address to pass as the
    // hidden `this` argument - rcc's '&' only takes the address of a
    // plain variable or array element (see this file's own header
    // comment), so the receiver here is restricted to exactly those two
    // shapes, plus 'this' itself (already a pointer - passed straight
    // through, no further '&'). A deeper chain (`a.b.method()`) isn't
    // supported as a method call's receiver, only for plain field
    // reads/writes (applyMember/applyMemberWithIndex, unrestricted).
    Chain methodCallChain(Chain cur, const std::string &method, KParser::CallOpContext *callOp, int line) {
        if (cur.type.base != BaseType::Struct) err(line, srcPath_, "'." + method + "(...)' needs a class value on its left");
        std::string tag = cur.type.structTag;
        auto sigIt = classMethodSigs_.find(tag);
        auto mIt = sigIt == classMethodSigs_.end() ? std::map<std::string, FuncSig>::iterator{} : sigIt->second.find(method);
        if (sigIt == classMethodSigs_.end() || mIt == sigIt->second.end()) {
            err(line, srcPath_, "'" + tag + "' has no method '" + method + "'");
        }
        FuncSig &sig = mIt->second;

        ExprPtr receiverPtr;
        if (isPointer(cur.type)) {
            receiverPtr = chainToRead(std::move(cur), line);
        } else if (cur.kind == Chain::PlainVar || cur.kind == Chain::ArrayElem) {
            ExprPtr receiverVal = chainToRead(std::move(cur), line);
            receiverPtr = makeUnary("&", std::move(receiverVal), line);
        } else {
            err(line, srcPath_,
                "a method call's receiver must be a plain variable, an array element, or 'this' - not a nested "
                "field or another call's result (K v1 limitation)");
        }

        std::vector<KParser::AssignExprContext *> argCtxs;
        if (callOp->argList()) argCtxs = callOp->argList()->assignExpr();
        if (argCtxs.size() != sig.params.size()) {
            err(line, srcPath_,
                "'" + method + "' needs " + std::to_string(sig.params.size()) + " argument(s), got " +
                    std::to_string(argCtxs.size()));
        }
        std::vector<ExprPtr> args;
        args.push_back(std::move(receiverPtr));
        for (auto *ae : argCtxs) args.push_back(lowerAssignExpr(ae));

        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Call;
        e->line = line;
        e->name = tag + "__" + method;
        e->args = std::move(args);
        Chain out;
        out.kind = Chain::Value;
        out.value = std::move(e);
        out.type = sig.isVoid ? Type{BaseType::Void} : sig.returnType;
        return out;
    }
};

}  // namespace

void KFrontend::parseAndMergeFile(const std::string &srcPath, const std::map<std::string, std::string> &,
                                   const std::vector<std::string> &, Program &combined) const {
    std::ifstream file(srcPath);
    if (!file) throw std::runtime_error(srcPath + ": could not open file");
    std::stringstream ss;
    ss << file.rdbuf();
    std::string source = ss.str();

    CountingErrorListener errors;

    antlr4::ANTLRInputStream input(source);
    KLexer lexer(&input);
    lexer.removeErrorListeners();
    lexer.addErrorListener(&errors);

    antlr4::CommonTokenStream tokens(&lexer);
    KParser parser(&tokens);
    parser.removeErrorListeners();
    parser.addErrorListener(&errors);

    KParser::ProgramContext *tree = parser.program();
    if (errors.count > 0) throw std::runtime_error(srcPath + ": syntax errors, not compiling");

    Lowerer lowerer(srcPath, combined);
    lowerer.lowerProgram(tree);
}

}  // namespace rcc
