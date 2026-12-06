#include "IRBuilder.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../StructLayout.h"

namespace rcc {

namespace {

[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Every direct `Call` target reachable from `e`, with the line of the
// call site - `CallPtr`'s own callee is a runtime-computed address, not
// traceable here, so it contributes nothing (a dead end for
// checkNonRecursiveFunctions() below, not an error).
void collectCallsInExpr(const ir::Expr *e, std::vector<std::pair<ir::Function *, int>> &out) {
    if (!e) return;
    if (e->kind == ir::ExprKind::Call && e->func) out.push_back({e->func, e->line});
    collectCallsInExpr(e->lhs.get(), out);
    collectCallsInExpr(e->rhs.get(), out);
    collectCallsInExpr(e->elseExpr.get(), out);
    for (const auto &a : e->args) collectCallsInExpr(a.get(), out);
}

void collectCallsInStmt(const ir::Stmt *s, std::vector<std::pair<ir::Function *, int>> &out) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block:
            for (const auto &c : s->body) collectCallsInStmt(c.get(), out);
            return;
        case ir::StmtKind::If:
            collectCallsInExpr(s->cond.get(), out);
            collectCallsInStmt(s->thenStmt.get(), out);
            collectCallsInStmt(s->elseStmt.get(), out);
            return;
        case ir::StmtKind::While:
            collectCallsInExpr(s->cond.get(), out);
            collectCallsInStmt(s->loopBody.get(), out);
            collectCallsInStmt(s->postStmt.get(), out);
            return;
        case ir::StmtKind::Return:
        case ir::StmtKind::LocalDecl:
        case ir::StmtKind::ExprStmt:
            collectCallsInExpr(s->initOrReturnOrExpr.get(), out);
            return;
        case ir::StmtKind::Break:
        case ir::StmtKind::Continue:
        case ir::StmtKind::Empty:
        case ir::StmtKind::Asm:
        case ir::StmtKind::Label:
        case ir::StmtKind::Goto:
            return;
    }
}

// DFS from `start` over same-file calls only, erroring the moment one
// leads back to `start` itself. A callee with no body in this compile
// (an `extern` function another file defines) is a dead end, the same
// honest "can't see past this file" limitation docs/language.md's own
// "Non-recursion" section names - it's the programmer's assertion to get
// right for that case, not something this check can verify.
void findCycleBackTo(const ir::Function *start, const ir::Function *cur,
                      const std::unordered_map<const ir::Function *, const ir::Stmt *> &bodyOf,
                      std::vector<const ir::Function *> &path, std::unordered_set<const ir::Function *> &visited) {
    auto it = bodyOf.find(cur);
    if (it == bodyOf.end()) return;
    std::vector<std::pair<ir::Function *, int>> calls;
    collectCallsInStmt(it->second, calls);
    for (const auto &[callee, line] : calls) {
        if (callee == start) {
            std::string chain = start->sourceName;
            for (const ir::Function *p : path) chain += " -> " + p->sourceName;
            chain += " -> " + start->sourceName;
            err(line, "'" + start->sourceName +
                          "' is declared '@nonrecursive' but its own call graph in this file leads back to "
                          "itself (" +
                          chain +
                          ") - a function asserting this can't also call back into itself, directly or "
                          "indirectly");
        }
        if (visited.insert(callee).second) {
            path.push_back(callee);
            findCycleBackTo(start, callee, bodyOf, path, visited);
            path.pop_back();
        }
    }
}

// For every '@nonrecursive' function, confirms its own same-file call
// graph never leads back to itself. See findCycleBackTo()'s own comment
// for exactly what this can and can't see.
void checkNonRecursiveFunctions(const ir::Program &prog) {
    std::unordered_map<const ir::Function *, const ir::Stmt *> bodyOf;
    for (const auto &fb : prog.functionBodies) bodyOf[fb.func] = fb.body.get();
    for (const auto &fb : prog.functionBodies) {
        if (!fb.func->isNonRecursive) continue;
        std::vector<const ir::Function *> path;
        std::unordered_set<const ir::Function *> visited{fb.func};
        findCycleBackTo(fb.func, fb.func, bodyOf, path, visited);
    }
}

// The non-throwing twin of findCycleBackTo() above, used to PROVE a
// function safe to auto-mark '@nonrecursive' rather than to validate
// an already-written assertion.
bool hasCycleBackTo(const ir::Function *start, const ir::Function *cur,
                     const std::unordered_map<const ir::Function *, const ir::Stmt *> &bodyOf,
                     std::unordered_set<const ir::Function *> &visited) {
    auto it = bodyOf.find(cur);
    if (it == bodyOf.end()) return false;
    std::vector<std::pair<ir::Function *, int>> calls;
    collectCallsInStmt(it->second, calls);
    for (const auto &[callee, line] : calls) {
        (void)line;
        if (callee == start) return true;
        if (visited.insert(callee).second && hasCycleBackTo(start, callee, bodyOf, visited)) return true;
    }
    return false;
}

// Every function whose own address is taken anywhere in this compile
// (`&f`, or a Global array initializer storing it, the
// `int g_xAddr[1] = {f};` idiom this language's own `&global`-as-a-
// runtime-value bug - see pcc's own docs/known-bugs.md - makes
// routine) - autoMarkNonRecursive() below never marks one of these,
// even when its own ordinary call graph looks cycle-free, since a
// function pointer can be called back into from a context that same
// graph walk can't see (e.g. as a callback from inside another call
// this same function makes).
void collectFuncAddressesInExpr(const ir::Expr *e, std::unordered_set<const ir::Function *> &out) {
    if (!e) return;
    if (e->kind == ir::ExprKind::Func && e->func) out.insert(e->func);
    collectFuncAddressesInExpr(e->lhs.get(), out);
    collectFuncAddressesInExpr(e->rhs.get(), out);
    collectFuncAddressesInExpr(e->elseExpr.get(), out);
    for (const auto &a : e->args) collectFuncAddressesInExpr(a.get(), out);
}

void collectFuncAddressesInStmt(const ir::Stmt *s, std::unordered_set<const ir::Function *> &out) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block:
            for (const auto &c : s->body) collectFuncAddressesInStmt(c.get(), out);
            return;
        case ir::StmtKind::If:
            collectFuncAddressesInExpr(s->cond.get(), out);
            collectFuncAddressesInStmt(s->thenStmt.get(), out);
            collectFuncAddressesInStmt(s->elseStmt.get(), out);
            return;
        case ir::StmtKind::While:
            collectFuncAddressesInExpr(s->cond.get(), out);
            collectFuncAddressesInStmt(s->loopBody.get(), out);
            collectFuncAddressesInStmt(s->postStmt.get(), out);
            return;
        case ir::StmtKind::Return:
        case ir::StmtKind::LocalDecl:
        case ir::StmtKind::ExprStmt:
            collectFuncAddressesInExpr(s->initOrReturnOrExpr.get(), out);
            return;
        case ir::StmtKind::Break:
        case ir::StmtKind::Continue:
        case ir::StmtKind::Empty:
        case ir::StmtKind::Asm:
        case ir::StmtKind::Label:
        case ir::StmtKind::Goto:
            return;
    }
}

// Whether `s` contains a raw `asm { ... }` block anywhere (including
// nested inside an `if`/`while`). A hand-written block can read or
// write `__fp`/`__sp`/`__retaddr`/a caller's own stack slot directly
// (the real continuation-capture idiom `sys/s1.c`'s own `swap()`
// uses, confirmed for real by a genuine regression caught testing
// this very pass: auto-marking `swap()`/`sysexit()` silently broke
// their own `*(fp+1)`-based resume mechanism, which depends on a real
// call frame existing - exactly what the leaf fast path removes) in
// ways this pass has no way to verify are still safe without one.
// Never auto-mark a function containing one; the programmer writing
// raw `asm{}` has already taken on verifying whatever it assumes
// about the frame by hand, same as an explicit `@nonrecursive` on
// such a function is a deliberate, individually-reasoned-about choice
// rather than something to also infer automatically elsewhere.
bool stmtHasAsm(const ir::Stmt *s) {
    if (!s) return false;
    switch (s->kind) {
        case ir::StmtKind::Asm:
            return true;
        case ir::StmtKind::Block:
            for (const auto &c : s->body) {
                if (stmtHasAsm(c.get())) return true;
            }
            return false;
        case ir::StmtKind::If:
            return stmtHasAsm(s->thenStmt.get()) || stmtHasAsm(s->elseStmt.get());
        case ir::StmtKind::While:
            return stmtHasAsm(s->loopBody.get()) || stmtHasAsm(s->postStmt.get());
        default:
            return false;
    }
}

// Auto-marks every function whose own visible call graph never leads
// back to itself as '@nonrecursive' (ir::Function::isNonRecursive) -
// the same leaf-storage codegen benefit (see Pdp7Codegen.cpp's own
// header) an explicit source annotation already gets, without
// requiring a human to notice and write the annotation by hand -
// exactly how two real, sizeable misses (a kernel's own
// `syscallDispatch()`, `smes()`/`rmes()`) went unnoticed for a long
// time in one downstream project. Uses the identical same-file-only
// call graph checkNonRecursiveFunctions() already validates an
// explicit assertion against - the same "can't see past an extern
// function this compile doesn't have a body for" limitation applies
// equally here, so this is no less sound than a careful human doing
// the exact same reasoning by hand; it just never forgets to. Skips
// anything already marked explicitly (never downgrades a human's own
// choice), anything whose address is ever taken (see
// collectFuncAddressesInStmt()'s own comment on why), and anything
// containing a raw `asm{}` block (see stmtHasAsm()'s own comment).
void autoMarkNonRecursive(ir::Program &prog, bool verbose) {
    std::unordered_map<const ir::Function *, const ir::Stmt *> bodyOf;
    for (const auto &fb : prog.functionBodies) bodyOf[fb.func] = fb.body.get();

    std::unordered_set<const ir::Function *> addressTaken;
    for (const auto &fb : prog.functionBodies) collectFuncAddressesInStmt(fb.body.get(), addressTaken);
    for (const auto &slot : prog.slots) {
        for (const ir::ArrayInitElem &elem : slot->arrayInit) {
            if (elem.isSymbol && elem.func) addressTaken.insert(elem.func);
        }
    }

    for (const auto &fb : prog.functionBodies) {
        if (fb.func->isNonRecursive || addressTaken.count(fb.func) || stmtHasAsm(fb.body.get())) continue;
        std::unordered_set<const ir::Function *> visited{fb.func};
        if (!hasCycleBackTo(fb.func, fb.func, bodyOf, visited)) {
            fb.func->isNonRecursive = true;
            if (verbose) {
                std::cerr << fb.func->sourceFile << ": auto-nonrecursive: fn " << fb.func->sourceName
                          << ": proved it never calls back into itself - marked '@nonrecursive'\n";
            }
        }
    }
}

// The right keyword for an error message naming an aggregate type/tag -
// every message that used to hardcode "struct" (back when a union
// couldn't exist) picks this instead, so it says the right thing for
// either.
const char *aggregateKeyword(BaseType base) { return base == BaseType::Union ? "union" : "struct"; }

std::string typeText(Type t) {
    std::string prefix = t.isUnsigned ? "unsigned " : "";
    std::string base;
    switch (t.base) {
        case BaseType::Char:
            base = "char";
            break;
        case BaseType::Short:
            base = "short";
            break;
        case BaseType::Int:
            base = "int";
            break;
        case BaseType::Long:
            base = "long";
            break;
        case BaseType::LongLong:
            base = "long long";
            break;
        case BaseType::Float:
            prefix.clear();
            base = "float";
            break;
        case BaseType::Double:
            prefix.clear();
            base = "double";
            break;
        case BaseType::Struct:
            base = "struct " + t.structTag;
            break;
        case BaseType::Union:
            base = "union " + t.structTag;
            break;
        case BaseType::Void:
            prefix.clear();
            base = "void";
            break;
    }
    return prefix + base + std::string(t.ptrDepth, '*');
}

// Warns on an explicit cast that narrows the value or flips signedness at
// the same width; implicit conversions are not checked. A pointer's isUnsigned
// describes its pointee, not its value, so a cast to or from a pointer is never
// a signedness change.
void warnRiskyCast(Type from, Type to, int line, const TypeWidths &widths) {
    if (from == to) return;
    int fromWidth = widthOf(from, widths);
    int toWidth = widthOf(to, widths);
    bool anyPointer = from.ptrDepth > 0 || to.ptrDepth > 0;
    if (toWidth < fromWidth) {
        std::cerr << "line " << line << ": warning: cast from '" << typeText(from) << "' to '" << typeText(to)
                   << "' narrows the value (" << fromWidth << " to " << toWidth << " byte(s)) and may lose data\n";
    } else if (toWidth == fromWidth && !anyPointer && from.isUnsigned != to.isUnsigned) {
        std::cerr << "line " << line << ": warning: cast from '" << typeText(from) << "' to '" << typeText(to)
                   << "' changes signedness - a negative value will be reinterpreted\n";
    }
}

int alignUp(int value, int align) {
    if (align <= 1) return value;
    return ((value + align - 1) / align) * align;
}

// Assigns every Local Slot reached from `s` its frameOffset in declaration
// order and returns the next unused offset. `nextOffset` starts at
// widthOf(Int, widths): one native int's reserved space every backend's
// prologue expects below the frame pointer.
int assignFrameOffsets(ir::Stmt *s, int nextOffset, const TypeWidths &widths) {
    if (!s) return nextOffset;
    switch (s->kind) {
        case ir::StmtKind::Block:
            for (auto &child : s->body) nextOffset = assignFrameOffsets(child.get(), nextOffset, widths);
            return nextOffset;
        case ir::StmtKind::If:
            nextOffset = assignFrameOffsets(s->thenStmt.get(), nextOffset, widths);
            return assignFrameOffsets(s->elseStmt.get(), nextOffset, widths);
        case ir::StmtKind::While:
            nextOffset = assignFrameOffsets(s->loopBody.get(), nextOffset, widths);
            return assignFrameOffsets(s->postStmt.get(), nextOffset, widths);
        case ir::StmtKind::LocalDecl: {
            // A struct local (scalar or array) aligns to its own
            // structAlign (the widest member's alignment, not the whole
            // struct's size) and is addressed ascending from its lowest
            // byte like an array - see ir::localOffsetDescendingWide()'s
            // own Struct exclusion - so it never takes the wide-scalar
            // branch below, even though its size is usually > an int's.
            if (isAggregateValue(s->declSlot->type)) {
                int align = s->declSlot->type.structAlign;
                int size = s->declSlot->type.structSize;
                nextOffset = alignUp(nextOffset, align);
                s->declSlot->frameOffset = nextOffset;
                int count = s->declSlot->arraySize > 0 ? s->declSlot->arraySize : 1;
                return nextOffset + size * count;
            }
            // A Local's lowest address is frameOffset + size - one int
            // (see ir::localLowOffset()), so a type wider than an int is
            // aligned by that address rather than by frameOffset itself.
            int elemWidth = widthOf(s->declSlot->type, widths);
            if (elemWidth > widths.intUnits) {
                nextOffset = alignUp(nextOffset - widths.intUnits, elemWidth) + widths.intUnits;
            } else {
                nextOffset = alignUp(nextOffset, elemWidth);
            }
            s->declSlot->frameOffset = nextOffset;
            int count = s->declSlot->arraySize > 0 ? s->declSlot->arraySize : 1;
            return nextOffset + elemWidth * count;
        }
        case ir::StmtKind::Return:
        case ir::StmtKind::Break:
        case ir::StmtKind::Continue:
        case ir::StmtKind::ExprStmt:
        case ir::StmtKind::Empty:
        case ir::StmtKind::Asm:
        case ir::StmtKind::Label:
        case ir::StmtKind::Goto:
            return nextOffset;
    }
    return nextOffset;
}

ir::ExprPtr wrapConvert(ir::ExprPtr inner, Type target, int line) {
    if (inner->type == target) return inner;
    auto conv = std::make_unique<ir::Expr>();
    conv->kind = ir::ExprKind::Convert;
    conv->line = line;
    conv->type = target;
    conv->lhs = std::move(inner);
    return conv;
}

// Integer promotion: a sub-Int-rank operand becomes signed Int.
ir::ExprPtr promote(ir::ExprPtr e, int line) {
    if (rank(e->type.base) < rank(BaseType::Int)) {
        return wrapConvert(std::move(e), Type{BaseType::Int, false}, line);
    }
    return e;
}

class Builder {
   public:
    Builder(bool allowExternal, const TypeWidths &widths, bool verbose)
        : allowExternal_(allowExternal), verbose_(verbose), widths_(widths) {}

    ir::Program build(const Program &prog) {
        registerStructs(prog);
        registerGlobalsAndFunctions(prog);
        for (const auto &fn : prog.functions) {
            if (!fn.body) continue;  // prototype only
            ir::Function *irFn = funcByName_[fn.name];

            pushScope();
            for (ir::Slot *p : irFn->params) declareLocal(p->sourceName, p, fn.line);
            currentReturnType_ = irFn->returnType;
            currentFunctionIsVoid_ = irFn->isVoid;
            currentFunctionName_ = fn.name;
            currentSourceFile_ = fn.sourceFile;
            currentFunctionLabels_.clear();
            collectLabels(fn.body.get());
            ir::StmtPtr body = buildStmt(*fn.body);
            popScope();
            int reserved = widthOf(Type{BaseType::Int, false}, widths_);
            // Rounds up to native int width so the stack pointer stays
            // aligned after a backend's frame reservation (some targets
            // fault on misaligned word access otherwise).
            irFn->frameSize = alignUp(assignFrameOffsets(body.get(), reserved, widths_), reserved) - reserved;

            ir::FunctionBody fb;
            fb.func = irFn;
            fb.body = std::move(body);
            fb.line = fn.line;
            prog_.functionBodies.push_back(std::move(fb));
        }
        autoMarkNonRecursive(prog_, verbose_);
        checkNonRecursiveFunctions(prog_);
        finalizeStaticLabels();
        return std::move(prog_);
    }

   private:
    // Reverts a file-scope 'static' global/function's sourceName back to its
    // plain C name whenever that name is otherwise unique across the whole
    // program - the common case, since mangleStaticName()'s "__rcc_local_"
    // file-qualified form only exists to keep two *same-named* statics in
    // different files from colliding at link time under separate
    // compilation. An asm {} block can only ever reasonably reference a
    // static by its plain name (there's no way to spell the mangled,
    // file-sanitized form from C source), so a static that doesn't actually
    // need disambiguating keeps the ordinary "g_name"-shaped label a user
    // would expect, while one that does still gets the safe mangled name.
    //
    // Skipped entirely under allowExternal_ (--format=coff/elf/macho): each
    // source file there gets its own buildIR() call, so this pass could only
    // ever see its own file's statics and would wrongly demangle every one
    // of them, defeating mangleStaticName()'s actual purpose - avoiding a
    // same-named static from a DIFFERENT file, compiled in a call this one
    // never sees, colliding at link time.
    void finalizeStaticLabels() {
        if (allowExternal_) return;
        std::unordered_map<std::string, int> count;
        for (const auto &slot : prog_.slots) {
            if (slot->kind != ir::SlotKind::Global) continue;
            auto it = staticGlobalPlainNames_.find(slot.get());
            count[it != staticGlobalPlainNames_.end() ? it->second : slot->sourceName]++;
        }
        for (const auto &fn : prog_.functions) {
            auto it = staticFuncPlainNames_.find(fn.get());
            count[it != staticFuncPlainNames_.end() ? it->second : fn->sourceName]++;
        }
        for (const auto &slot : prog_.slots) {
            auto it = staticGlobalPlainNames_.find(slot.get());
            if (it != staticGlobalPlainNames_.end() && count[it->second] == 1) slot->sourceName = it->second;
        }
        for (const auto &fn : prog_.functions) {
            auto it = staticFuncPlainNames_.find(fn.get());
            if (it != staticFuncPlainNames_.end() && count[it->second] == 1) fn->sourceName = it->second;
        }
    }
    // Resolves every struct tag's member offsets/size/alignment once,
    // up front - every other type boundary (globals, locals, params,
    // casts, sizeof) just looks a tag up here via resolveStructType(),
    // never recomputes a layout itself. A by-value member (nested struct/
    // union, not a pointer to one) must still name an already-registered
    // tag, matching this subset's define-before-use rule elsewhere (see
    // grammar/c/CParser.g4's own structDecl comment) - its own offset
    // depends on that tag's real size. A pointer member doesn't: a pointer
    // is always one native int wide regardless of its pointee (see
    // widthOf()'s own comment), so resolveMemberStructType() below only
    // requires the tag to be declared somewhere in this translation unit,
    // letting a struct name itself via a pointer field (self-referential,
    // e.g. `struct mount *parent` inside `struct mount`) or forward-
    // reference a tag this loop hasn't reached yet. Such a member's own
    // structSize/structAlign are left at their zero default until the
    // backpatch loop below, once every tag is fully registered.
    void registerStructs(const Program &prog) {
        std::unordered_set<std::string> declaredTags;
        for (const auto &sd : prog.structs) declaredTags.insert(sd.tag);

        for (const auto &sd : prog.structs) {
            if (structsByTag_.count(sd.tag)) {
                err(sd.line, "redefinition of '" + std::string(sd.isUnion ? "union" : "struct") + " " + sd.tag + "'");
            }
            std::vector<StructMember> members;
            members.reserve(sd.members.size());
            for (const auto &m : sd.members) {
                StructMember sm;
                sm.name = m.name;
                sm.type = resolveMemberStructType(m.type, m.line, declaredTags);
                sm.arraySize = m.arraySize;
                members.push_back(std::move(sm));
            }
            StructLayout layout = sd.isUnion ? computeUnionLayout(sd.tag, members, widths_, sd.packed)
                                              : computeStructLayout(sd.tag, members, widths_, sd.packed);
            if (sd.packed) checkPackedAlignmentSafety(layout, sd.line);
            structsByTag_[sd.tag] = std::move(layout);
        }

        // Backpatch every pointer-to-struct/union member's structSize/structAlign, left at
        // zero above for a self- or forward-referenced tag, now that every tag in this loop
        // has its own real layout registered.
        for (auto &entry : structsByTag_) {
            for (auto &m : entry.second.members) {
                if (m.type.ptrDepth == 0) continue;  // by-value members were fully resolved above
                if (m.type.base != BaseType::Struct && m.type.base != BaseType::Union) continue;
                auto it = structsByTag_.find(m.type.structTag);
                if (it != structsByTag_.end()) {
                    m.type.structSize = it->second.size;
                    m.type.structAlign = it->second.align;
                }
            }
        }
    }

    // Like resolveStructType(), but for a struct/union's own member types while
    // registerStructs() is still building structsByTag_ - see that function's own comment for
    // why a pointer member only needs its tag declared (checked against declaredTags), not
    // yet fully registered, while a by-value member still needs the full lookup (and its real
    // size/align) immediately.
    Type resolveMemberStructType(Type t, int line, const std::unordered_set<std::string> &declaredTags) {
        if ((t.base != BaseType::Struct && t.base != BaseType::Union) || t.ptrDepth == 0) {
            return resolveStructType(t, line);
        }
        if (!declaredTags.count(t.structTag)) {
            err(line, "'" + std::string(aggregateKeyword(t.base)) + " " + t.structTag +
                          "' is used before it's defined (or never defined) - this subset requires its "
                          "full definition, textually earlier, before any use of its tag");
        }
        return t;
    }

    // '@packed' drops inter-member padding on every backend alike, but whether a backend's
    // hardware (or this codegen's own wide-load/store sequences) tolerates a misaligned
    // multi-byte access varies - several of rcc's targets (word-addressed machines, several
    // RISC load/store ISAs) fault or misbehave on one. Rather than special-case per backend,
    // this rejects any packed layout that would need one, on every backend alike: a loud
    // compile error instead of a silent miscompile on whichever backend actually can't do it.
    // A member with alignment 1 (a `char`, or an array of `char`) can never be misaligned, so
    // this only ever fires for a multi-byte scalar/array/nested-struct member.
    void checkPackedAlignmentSafety(const StructLayout &layout, int line) {
        for (const auto &m : layout.members) {
            int align = isAggregateValue(m.type) ? m.type.structAlign : widthOf(m.type, widths_);
            if (align > 1 && m.byteOffset % align != 0) {
                err(line, "'" + std::string(layout.isUnion ? "union" : "struct") + " " + layout.tag +
                              "' member '" + m.name + "' would sit at byte offset " + std::to_string(m.byteOffset) +
                              " under '@packed', which isn't a multiple of its own " + std::to_string(align) +
                              "-byte alignment - some backends can't access a misaligned multi-byte value; "
                              "reorder this " + std::string(layout.isUnion ? "union" : "struct") +
                              "'s members so every multi-byte member lands on its own alignment boundary");
            }
        }
    }

    // Fills in structSize/structAlign for a struct-typed Type (any
    // ptrDepth - base/structTag always describe the pointee, so a
    // pointer-to-struct's pointee is resolved the same way). A no-op for
    // every non-struct Type, so every call site below is safe to apply
    // unconditionally. Also where every declared Float/Double type gets
    // checked against this target's own TypeWidths: floatUnits/doubleUnits
    // default to 0 (Backend::floatSupport()'s safe default, see
    // codegen/Codegen.h), so a backend not explicitly migrated to support
    // the type hard-fails here, once, before any Slot with that type ever
    // reaches a backend's own codegen - rather than silently laying out a
    // zero-width Global/Local/Param and letting the real bug surface as
    // some unrelated, confusing failure downstream.
    Type resolveStructType(Type t, int line) {
        if (t.base == BaseType::Float && widths_.floatUnits == 0) {
            err(line, "'float' is not supported on this target");
        }
        if (t.base == BaseType::Double && widths_.doubleUnits == 0) {
            err(line, "'double' is not supported on this target");
        }
        if (t.base != BaseType::Struct && t.base != BaseType::Union) return t;
        auto it = structsByTag_.find(t.structTag);
        if (it == structsByTag_.end()) {
            err(line, "'" + std::string(aggregateKeyword(t.base)) + " " + t.structTag +
                          "' is used before it's defined (or never defined) - this subset requires its "
                          "full definition, textually earlier, before any use of its tag");
        }
        t.structSize = it->second.size;
        t.structAlign = it->second.align;
        return t;
    }

    // By-value struct parameters/returns need their own calling-convention
    // support, which this subset doesn't implement - only a pointer to a
    // struct/union is allowed in either position. `void` (base == Void,
    // ptrDepth == 0 - the bare, incomplete type, never `void*`) is likewise
    // never a real value anywhere this is called, including every pointer
    // dereference (whose pointee Type this is also checked against).
    void rejectIncompleteByValue(Type t, int line, const char *what) {
        if (t.base == BaseType::Void && t.ptrDepth == 0) {
            err(line, std::string(what) + " can't have type 'void' - dereferencing a 'void *' needs a cast "
                                            "to a concrete pointer type first");
        }
        if (isAggregateValue(t)) {
            err(line, std::string(what) + " can't be a " + aggregateKeyword(t.base) + " by value - use a pointer "
                                            "to it instead (e.g. '" +
                          aggregateKeyword(t.base) + " " + t.structTag + " *')");
        }
    }

    // 'const' is tracked per-slot (the named object itself), not per-level on
    // Type - a pointer's own const-ness and its pointee's are indistinguishable
    // here, so a write through a pointer is never rejected on this basis (see
    // docs/language.md's "Const declarations").
    void rejectConstWrite(const ir::Slot *slot, const std::string &name, int line) {
        if (slot->isConst) {
            err(line, "assignment to '" + name + "' - it's declared 'const'");
        }
    }

    void registerGlobalsAndFunctions(const Program &prog) {
        for (const auto &g : prog.globals) {
            if (globalByName_.count(g.name)) err(g.line, "redeclaration of global '" + g.name + "'");
            ir::Slot *slot = allocSlot(ir::SlotKind::Global, g.name, g.arraySize, g.arrayDims);
            slot->type = resolveStructType(g.type, g.line);
            // Registers an 'extern' global's kind (data) before any
            // '&name'/array-init element elsewhere in this file is resolved.
            if (g.isExternDecl) {
                slot->isExternal = true;
                slot->isConst = g.isConst;
                slot->isVolatile = g.isVolatile;
                slot->sourceFile = g.sourceFile;
                globalByName_[g.name] = slot;
                continue;
            }
            if (isAggregateValue(slot->type) && g.hasInit) {
                err(g.line, "a " + std::string(aggregateKeyword(slot->type.base)) +
                                 " global can't have an initializer yet - set its fields after "
                                 "declaration instead");
            }
            slot->hasInit = g.hasInit;
            bool slotIsFloat = slot->type.base == BaseType::Float || slot->type.base == BaseType::Double;
            // The initializer literal's own kind (int vs float syntax) doesn't have to match the
            // declared type any more than it would in a general expr - 'double x = 5;'/'int x =
            // 3.9;' are both ordinary implicit conversions in C, so coerce here rather than
            // storing whichever literal kind the source happened to spell and leaving the other
            // field at its default (reading the wrong one back as 0 - a silent miscompile, not a
            // real conversion).
            if (slotIsFloat) {
                slot->floatInitValue = g.hasFloatInit ? g.floatInitValue : static_cast<double>(g.initValue);
            } else {
                slot->initValue = g.hasFloatInit ? static_cast<long>(g.floatInitValue) : g.initValue;
            }
            // arrayInit is resolved in a second pass below, so a forward
            // reference to a later name in this file still resolves.
            slot->hasAddress = g.hasAddress;
            slot->address = g.address;
            slot->isStatic = g.isStatic;
            slot->isConst = g.isConst;
            slot->isVolatile = g.isVolatile;
            if (g.isStatic) {
                staticGlobalPlainNames_[slot] = g.name;
                slot->staticPlainName = g.name;
                slot->sourceName = mangleStaticName(g.sourceFile, g.name);
            }
            slot->sourceFile = g.sourceFile;
            globalByName_[g.name] = slot;
        }
        // A prototype only stands in for its function under separate compilation, and only when
        // nothing else in this compile defines or `extern`-declares that name.
        std::unordered_set<std::string> declaredOtherwise;
        for (const auto &fn : prog.functions) {
            if (!fn.isPrototype) declaredOtherwise.insert(fn.name);
        }
        for (const auto &fn : prog.functions) {
            if (fn.isPrototype && (!allowExternal_ || declaredOtherwise.count(fn.name) || funcByName_.count(fn.name))) {
                continue;
            }
            if (funcByName_.count(fn.name)) err(fn.line, "redefinition of function '" + fn.name + "'");
            auto irFn = std::make_unique<ir::Function>();
            irFn->id = nextFuncId_++;
            irFn->sourceName = fn.name;
            irFn->returnType = resolveStructType(fn.returnType, fn.line);
            irFn->isVoid = fn.isVoid;
            irFn->sourceFile = fn.sourceFile;
            if (!fn.isVoid) rejectIncompleteByValue(irFn->returnType, fn.line, "a function's return type");
            // Registers an 'extern' function's name before any '&name'/
            // array-init element referring to it is resolved.
            if (fn.isExternDecl || fn.isPrototype) {
                irFn->isExternal = true;
                irFn->hasPrototype = true;
                // Trusted, not verified: the real definition (in
                // another file, by construction) might not actually
                // be `@nonrecursive`, or might not actually match
                // this prototype's own param list - see
                // Pdp7Codegen.h's own fast-call eligibility check for
                // what this claim unlocks and why a mismatch fails
                // loud (an undefined `_fast` entry symbol at link
                // time) rather than silently.
                irFn->isNonRecursive = fn.isNonRecursive;
                irFn->isInlineArgsEligible = fn.isInlineArgsEligible;
                for (const auto &p : fn.params) {
                    Type pt = resolveStructType(p.type, fn.line);
                    rejectIncompleteByValue(pt, fn.line, "a function parameter");
                    irFn->prototypeParams.push_back(pt);
                }
                funcByName_[fn.name] = irFn.get();
                prog_.functions.push_back(std::move(irFn));
                continue;
            }
            irFn->hasAddress = fn.hasAddress;
            irFn->address = fn.address;
            irFn->isStatic = fn.isStatic;
            irFn->isNonRecursive = fn.isNonRecursive;
            irFn->isInlineArgsEligible = fn.isInlineArgsEligible;
            if (fn.isStatic) {
                staticFuncPlainNames_[irFn.get()] = fn.name;
                irFn->staticPlainName = fn.name;
                irFn->sourceName = mangleStaticName(fn.sourceFile, fn.name);
            }
            // Params start past a two-native-int reservation for the saved
            // frame pointer/return address. Each param occupies at least one
            // native int's width (a caller pushes whole words), wider only
            // for a type wider than int.
            int intWidth = widthOf(Type{BaseType::Int, false}, widths_);
            int paramOffset = 2 * intWidth;
            for (size_t i = 0; i < fn.params.size(); i++) {
                ir::Slot *p = allocSlot(ir::SlotKind::Param, fn.params[i].name);
                p->type = resolveStructType(fn.params[i].type, fn.line);
                rejectIncompleteByValue(p->type, fn.line, "a function parameter");
                p->isConst = fn.params[i].isConst;
                p->isRegister = fn.params[i].isRegister;
                p->isVolatile = fn.params[i].isVolatile;
                p->ownerFunctionName = fn.name;
                p->paramIndex = static_cast<int>(i);
                // No alignUp: the caller's push sequence lays params
                // back-to-back with no gap.
                int w = std::max(widthOf(p->type, widths_), intWidth);
                p->frameOffset = paramOffset;
                paramOffset += w;
                irFn->params.push_back(p);
            }
            funcByName_[fn.name] = irFn.get();
            prog_.functions.push_back(std::move(irFn));
        }
        // Only a directly-runnable program needs its own `main`; an object
        // file (allowExternal_) doesn't. A defined main is still checked.
        if (!allowExternal_ && !funcByName_.count("main")) throw std::runtime_error("no 'main' function defined");
        if (funcByName_.count("main") && !funcByName_["main"]->params.empty()) {
            throw std::runtime_error("'main' must take no parameters");
        }

        for (const auto &g : prog.globals) {
            ir::Slot *slot = globalByName_[g.name];
            slot->arrayInit = resolveArrayInit(g.arrayInit, slot->type, g.line);
        }
    }

    // Resolves each ArrayInitElem to IR form: a literal passes through; a
    // symbol is tried as a variable then a function (same order as
    // buildAddressableOperand's "&name"). An unresolvable name is a hard
    // error rather than a guess, since there's no way to tell a function
    // address from a data address apart otherwise — the file must declare
    // it 'extern'.
    std::vector<ir::ArrayInitElem> resolveArrayInit(const std::vector<ArrayInitElem> &elems, Type elemType,
                                                     int line) {
        bool elemIsFloat = elemType.base == BaseType::Float || elemType.base == BaseType::Double;
        std::vector<ir::ArrayInitElem> out;
        out.reserve(elems.size());
        for (const auto &e : elems) {
            ir::ArrayInitElem ie;
            if (!e.isSymbol) {
                // Same "the literal's own kind doesn't have to match the declared type" coercion
                // as a scalar initializer's - see the Global/static-local coercion above.
                if (elemIsFloat) {
                    ie.isFloat = true;
                    ie.floatValue = e.isFloat ? e.floatValue : static_cast<double>(e.value);
                } else {
                    ie.value = e.isFloat ? static_cast<long>(e.floatValue) : e.value;
                }
                out.push_back(ie);
                continue;
            }
            ie.isSymbol = true;
            if (ir::Slot *slot = resolveVarOrNull(e.symbolName)) {
                ie.slot = slot;
            } else if (auto fit = funcByName_.find(e.symbolName); fit != funcByName_.end()) {
                ie.func = fit->second;
            } else {
                err(line, "'" + e.symbolName +
                              "' in array initializer is neither defined nor declared in this file - say "
                              "whether it's a function or data defined elsewhere with 'extern <type> " +
                              e.symbolName + "(...);' or 'extern <type> " + e.symbolName + "[N];'");
            }
            out.push_back(ie);
        }
        return out;
    }

    // Creates (and caches) an external Function on a miss, only when
    // allowExternal_ is set; otherwise nullptr.
    ir::Function *resolveExternalFunc(const std::string &name) {
        if (!allowExternal_) return nullptr;
        auto it = funcByName_.find(name);
        if (it != funcByName_.end()) return it->second;
        auto irFn = std::make_unique<ir::Function>();
        irFn->id = nextFuncId_++;
        irFn->sourceName = name;
        irFn->isExternal = true;
        ir::Function *raw = irFn.get();
        funcByName_[name] = raw;
        prog_.functions.push_back(std::move(irFn));
        return raw;
    }

    ir::Slot *resolveExternalVar(const std::string &name) {
        if (!allowExternal_) return nullptr;
        auto it = globalByName_.find(name);
        if (it != globalByName_.end()) return it->second;
        ir::Slot *slot = allocSlot(ir::SlotKind::Global, name);
        slot->isExternal = true;
        globalByName_[name] = slot;
        return slot;
    }

    // A 'static' global/function/local needs internal linkage: under real
    // separate compilation (--format=coff/elf/macho), its name must not
    // collide with another translation unit's own same-named 'static'
    // symbol at link time (GenericLinker treats any two same-named defined
    // symbols as a duplicate-symbol error, with no notion of per-file
    // visibility). Folding the originating source file into the name, not
    // just the bare C name, keeps every 'static' symbol unique across
    // files without the linker needing to know about linkage at all. The
    // "__rcc_local_" prefix additionally gets this symbol hidden/unexported
    // for whichever backends' object writers already sniff that exact
    // prefix for compiler-internal labels (see e.g. CoffFormat.cpp's/
    // ElfFormat.cpp's own isRccLocalSymbol()) - a side benefit on those
    // backends, not something every backend's object writer honors.
    std::string mangleStaticName(const std::string &sourceFile, const std::string &name) {
        std::string sanitized;
        for (char c : sourceFile) sanitized += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
        return "__rcc_local_" + sanitized + "_" + name;
    }

    ir::Slot *allocSlot(ir::SlotKind kind, const std::string &name, int arraySize = 0,
                        std::vector<int> arrayDims = {}) {
        auto slot = std::make_unique<ir::Slot>();
        slot->id = nextSlotId_++;
        slot->sourceName = name;
        slot->kind = kind;
        slot->arraySize = arraySize;
        slot->arrayDims = std::move(arrayDims);
        ir::Slot *raw = slot.get();
        prog_.slots.push_back(std::move(slot));
        return raw;
    }

    void pushScope() { scopes_.emplace_back(); }
    void popScope() { scopes_.pop_back(); }

    void declareLocal(const std::string &sourceName, ir::Slot *slot, int line) {
        if (scopes_.empty()) err(line, "internal: no active scope for local declaration");
        if (scopes_.back().count(sourceName)) err(line, "redeclaration of '" + sourceName + "' in the same block");
        scopes_.back()[sourceName] = slot;
    }

    // Local scopes and this-file globals only; no external-var
    // auto-creation. Lets callers distinguish "not a variable" (try a
    // function name) from "not declared anywhere".
    ir::Slot *resolveVarOrNull(const std::string &name) {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) return found->second;
        }
        auto git = globalByName_.find(name);
        if (git != globalByName_.end()) return git->second;
        return nullptr;
    }

    ir::Slot *resolveVar(const std::string &name, int line) {
        if (ir::Slot *slot = resolveVarOrNull(name)) return slot;
        if (ir::Slot *ext = resolveExternalVar(name)) return ext;
        err(line, "undefined variable '" + name + "'");
    }

    ir::Function *resolveFunc(const std::string &name, size_t argc, int line) {
        auto it = funcByName_.find(name);
        if (it == funcByName_.end()) {
            if (ir::Function *ext = resolveExternalFunc(name)) return ext;
            err(line, "call to undefined function '" + name + "'");
        }
        ir::Function *fn = it->second;
        // An external function with no `extern` prototype has no parameter
        // list to check against; the call site's argument count is trusted.
        size_t expected = fn->isExternal ? fn->prototypeParams.size() : fn->params.size();
        if ((!fn->isExternal || fn->hasPrototype) && expected != argc) {
            err(line, "'" + name + "' expects " + std::to_string(expected) + " argument(s), got " +
                          std::to_string(argc));
        }
        return fn;
    }

    // A lazily auto-created external global starts shaped as a scalar
    // (arraySize == 0), since there's no declaration here to learn its real
    // shape from. Indexing it anywhere in this file proves it's
    // array-shaped; mark it retroactively (any nonzero placeholder works —
    // only "is this an array at all" matters for addressing, never the
    // real size).
    void markIndexedIfExternal(ir::Slot *slot) {
        if (slot->isExternal && slot->arraySize == 0) slot->arraySize = 1;
    }

    // `slot[idx]` on a plain pointer variable means `*(slot+idx)`, not a
    // real array's Index codegen: Index scales by slot->type, which for a
    // pointer variable is the pointer's own type, not its pointee. Lowering
    // to pointer arithmetic here reuses the existing +/deref machinery
    // instead. Returns the scaled `slot+idx` value itself; callers deref it.
    ir::ExprPtr buildPointerIndexAddr(ir::Slot *slot, const Expr &idxExpr, int line) {
        auto ptrVar = std::make_unique<ir::Expr>();
        ptrVar->kind = ir::ExprKind::Var;
        ptrVar->line = line;
        ptrVar->slot = slot;
        ptrVar->type = slot->type;
        return buildPointerBinary("+", std::move(ptrVar), buildExpr(idxExpr), line);
    }

    // `e.lhs` alone for a one-dimensional access (the common case, and the
    // only one `slot->arrayDims` ever needs to say nothing about); for a
    // real array declared with more than one dimension and indexed with
    // more than one subscript (`a[i][j]`, e.indices holds all of them),
    // combines them row-major into the one linear element index every
    // other reader of an Index/Assign/CompoundAssign (every codegen
    // backend among them) already expects: idx0*dims[1]*...*dims[N-1] +
    // idx1*dims[2]*...*dims[N-1] + ... + idxN-1.
    ir::ExprPtr buildArrayIndexOffset(ir::Slot *slot, const Expr &e, int line) {
        size_t declaredDims = slot->arrayDims.size();
        size_t suppliedIndices = e.indices.empty() ? 1 : e.indices.size();
        if (declaredDims <= 1) {
            if (suppliedIndices > 1) {
                // An implicitly-external name (no 'extern int
                // name[...][...];' anywhere in this file) never got any
                // declared dimensions to combine a real multi-subscript
                // access against - see this function's own comment.
                err(line, "'" + e.name +
                              "' is indexed with more than one subscript but was never declared with its own "
                              "dimension sizes - add an 'extern ... " + e.name + "[...][...];' declaring them");
            }
            return buildExpr(*e.lhs);
        }
        if (suppliedIndices != declaredDims) {
            err(line, "'" + e.name + "' was declared with " + std::to_string(declaredDims) +
                          " dimensions but indexed with " + std::to_string(suppliedIndices));
        }
        Type intTy{BaseType::Int, false};
        ir::ExprPtr acc = buildExpr(*e.indices[0]);
        for (size_t i = 1; i < slot->arrayDims.size(); ++i) {
            auto mul = std::make_unique<ir::Expr>();
            mul->kind = ir::ExprKind::Binary;
            mul->op = "*";
            mul->line = line;
            mul->type = intTy;
            mul->lhs = std::move(acc);
            mul->rhs = makeIntLit(slot->arrayDims[i], intTy, line);
            auto add = std::make_unique<ir::Expr>();
            add->kind = ir::ExprKind::Binary;
            add->op = "+";
            add->line = line;
            add->type = intTy;
            add->lhs = std::move(mul);
            add->rhs = buildExpr(*e.indices[i]);
            acc = std::move(add);
        }
        return acc;
    }

    // Resolves a Var/Index/function-name operand for `&`, skipping the
    // bare-array check below: &arr is the array's address, &f is f's entry
    // address (never a call). A bare IDENT is tried as a variable, then a
    // function; see resolveArrayInit for why an unresolved name errors
    // rather than guessing.
    ir::ExprPtr buildAddressableOperand(const Expr &e) {
        auto out = std::make_unique<ir::Expr>();
        out->line = e.line;
        if (e.kind == ExprKind::Var) {
            if (ir::Slot *slot = resolveVarOrNull(e.name)) {
                out->kind = ir::ExprKind::Var;
                out->slot = slot;
                out->type = slot->type;
                return out;
            }
            auto fit = funcByName_.find(e.name);
            if (fit != funcByName_.end()) {
                out->kind = ir::ExprKind::Func;
                out->func = fit->second;
                return out;
            }
            err(e.line, "'" + e.name +
                            "' is neither defined nor declared in this file - say whether it's a function or "
                            "data defined elsewhere with 'extern <type> " +
                            e.name + "(...);' or 'extern <type> " + e.name + "[N];'");
        }
        if (e.kind == ExprKind::Index) {
            // Only reached for a real array; `&p[i]` on a pointer variable
            // is intercepted earlier, in the Unary "&" case below.
            out->kind = ir::ExprKind::Index;
            out->slot = resolveVar(e.name, e.line);
            out->type = out->slot->type;
            markIndexedIfExternal(out->slot);
            out->lhs = buildArrayIndexOffset(out->slot, e, e.line);
            return out;
        }
        err(e.line, "'&' requires a plain variable, array element, or function name, e.g. &x, &arr[i], or &f");
    }

    ir::ExprPtr makeIntLit(long value, Type type, int line) {
        auto lit = std::make_unique<ir::Expr>();
        lit->kind = ir::ExprKind::IntLit;
        lit->line = line;
        lit->type = type;
        lit->intValue = value;
        return lit;
    }

    // Resolves `baseAst`'s own address, as a char*-typed pointer
    // expression (so a later +offset step is byte-exact, unscaled), and
    // its value's own Type (needed to look its struct tag up) - used by
    // buildMemberAddr for '.' (never for '->', which already holds a
    // pointer value with no address-of step needed). Mirrors
    // buildAddressableOperand's own Var/Index/pointer-indexing handling
    // for '&', since a struct value reached through '.' is addressable in
    // exactly the same shapes: a plain variable, a real array element, a
    // pointer variable indexed as an array (*(p+i), not a real element),
    // a dereferenced pointer, or another member access to recurse into.
    std::pair<ir::ExprPtr, Type> addressableStructValue(const Expr &baseAst) {
        Type charPtr(BaseType::Char, false, 1);
        if (baseAst.kind == ExprKind::Index) {
            if (ir::Slot *slot = resolveVar(baseAst.name, baseAst.line);
                slot->arraySize == 0 && isPointer(slot->type)) {
                // p[i] on a pointer-to-struct variable is *(p+i): the
                // pointee is the struct value, not a real array element.
                ir::ExprPtr sum = buildPointerIndexAddr(slot, *baseAst.lhs, baseAst.line);
                Type pointee = pointeeOf(sum->type);
                return {wrapConvert(std::move(sum), charPtr, baseAst.line), pointee};
            }
        }
        if (baseAst.kind == ExprKind::Var || baseAst.kind == ExprKind::Index) {
            ir::ExprPtr operand = buildAddressableOperand(baseAst);
            Type t = operand->type;
            auto addr = std::make_unique<ir::Expr>();
            addr->kind = ir::ExprKind::Unary;
            addr->op = "&";
            addr->line = baseAst.line;
            addr->type = charPtr;
            addr->rhs = std::move(operand);
            return {std::move(addr), t};
        }
        if (baseAst.kind == ExprKind::Unary && baseAst.op == "*") {
            ir::ExprPtr inner = buildExpr(*baseAst.rhs);
            if (!isPointer(inner->type)) err(baseAst.line, "'*' here must dereference a pointer to struct");
            Type pointee = pointeeOf(inner->type);
            return {wrapConvert(std::move(inner), charPtr, baseAst.line), pointee};
        }
        if (baseAst.kind == ExprKind::MemberAccess || baseAst.kind == ExprKind::MemberAssign ||
            baseAst.kind == ExprKind::CompoundMemberAssign) {
            Type memberType;
            ir::ExprPtr addr = buildMemberAddr(baseAst, memberType);
            return {std::move(addr), memberType};
        }
        err(baseAst.line, "'.' requires an addressable struct value (a variable, array element, pointer "
                            "dereference, or another member)");
    }

    // Resolves a MemberAccess/MemberAssign/CompoundMemberAssign AST node
    // (all three share the same lhs/name/viaPointer/memberIndex shape -
    // see AST.h) to the byte address of its named member, as a
    // char*-typed pointer expression - never dereferenced; callers wrap
    // the result in Unary"*" for a read or DerefAssign/
    // CompoundDerefAssign for a write, both of which key their load/
    // store width off their own node's `type`, not this pointer's,
    // exactly the way plain pointer dereference already does on every
    // backend. `outMemberType` receives the member's own resolved Type.
    // `e.memberIndex`, when set, indexes into a member that's itself an
    // array (e.g. buf.data[2]) in the same step; `outMemberType` becomes
    // the array's element type in that case.
    ir::ExprPtr buildMemberAddr(const Expr &e, Type &outMemberType) {
        ir::ExprPtr basePtr;
        std::string structTag;
        Type charPtr(BaseType::Char, false, 1);
        if (e.viaPointer) {
            ir::ExprPtr base = buildExpr(*e.lhs);
            if (!isPointer(base->type) || base->type.ptrDepth != 1 ||
                (base->type.base != BaseType::Struct && base->type.base != BaseType::Union)) {
                err(e.line, "'->' requires a pointer to a struct or union");
            }
            structTag = base->type.structTag;
            basePtr = wrapConvert(std::move(base), charPtr, e.line);
        } else {
            auto [addr, valueType] = addressableStructValue(*e.lhs);
            if ((valueType.base != BaseType::Struct && valueType.base != BaseType::Union) ||
                valueType.ptrDepth != 0) {
                err(e.line, "'.' requires a struct or union value - use '->' on a pointer instead");
            }
            structTag = valueType.structTag;
            basePtr = std::move(addr);
        }

        auto tagIt = structsByTag_.find(structTag);
        if (tagIt == structsByTag_.end()) err(e.line, "internal: unresolved struct/union tag '" + structTag + "'");
        const StructMember *member = nullptr;
        for (auto &m : tagIt->second.members) {
            if (m.name == e.name) {
                member = &m;
                break;
            }
        }
        if (!member) {
            err(e.line, "'" + std::string(tagIt->second.isUnion ? "union" : "struct") + " " + structTag +
                             "' has no member named '" + e.name + "'");
        }

        Type nativeInt(BaseType::Int, false);
        ir::ExprPtr offset = makeIntLit(member->byteOffset, nativeInt, e.line);
        if (e.memberIndex) {
            if (member->arraySize <= 0) err(e.line, "'" + e.name + "' isn't an array member - remove the '[...]'");
            ir::ExprPtr idx = promote(buildExpr(*e.memberIndex), e.line);
            int elemWidth = widthOf(member->type, widths_);
            if (elemWidth != 1) {
                auto scaled = std::make_unique<ir::Expr>();
                scaled->kind = ir::ExprKind::Binary;
                scaled->line = e.line;
                scaled->op = "*";
                scaled->type = nativeInt;
                scaled->lhs = std::move(idx);
                scaled->rhs = makeIntLit(elemWidth, nativeInt, e.line);
                idx = std::move(scaled);
            }
            auto sum = std::make_unique<ir::Expr>();
            sum->kind = ir::ExprKind::Binary;
            sum->line = e.line;
            sum->op = "+";
            sum->type = nativeInt;
            sum->lhs = std::move(offset);
            sum->rhs = std::move(idx);
            offset = std::move(sum);
        } else if (member->arraySize > 0) {
            err(e.line, "'" + e.name + "' is an array member - use '" + e.name + "[i]'");
        }

        outMemberType = member->type;

        auto addrOut = std::make_unique<ir::Expr>();
        addrOut->kind = ir::ExprKind::Binary;
        addrOut->line = e.line;
        addrOut->op = "+";
        addrOut->type = charPtr;
        addrOut->lhs = std::move(basePtr);
        addrOut->rhs = std::move(offset);
        return addrOut;
    }

    // Pointer arithmetic/comparison, called once either operand is a real
    // pointer: ptr +/- int (scaled by pointee width), ptr - ptr of the same
    // type (scaled address difference), and comparisons (unsigned
    // native-word compare). Anything else on a pointer operand is rejected.
    ir::ExprPtr buildPointerBinary(const std::string &op, ir::ExprPtr lhs, ir::ExprPtr rhs, int line) {
        if (op == "==" || op == "!=" || op == "<" || op == "<=" || op == ">" || op == ">=") {
            Type word = Type{BaseType::Int, true};
            auto out = std::make_unique<ir::Expr>();
            out->kind = ir::ExprKind::Binary;
            out->line = line;
            out->op = op;
            out->type = Type{BaseType::Int, false};
            out->lhs = wrapConvert(std::move(lhs), word, line);
            out->rhs = wrapConvert(std::move(rhs), word, line);
            return out;
        }
        if (op != "+" && op != "-") {
            err(line, "'" + op + "' is not defined on a pointer operand");
        }

        bool lhsPtr = isPointer(lhs->type);
        bool rhsPtr = isPointer(rhs->type);

        if (lhsPtr && rhsPtr) {
            if (op != "-") err(line, "'+' between two pointers is invalid - did you mean '-'?");
            if (lhs->type != rhs->type) err(line, "'-' between pointers to different types");
            rejectVoidPointerArith(lhs->type, line);
            // Stays at native int width, not a wider result type: tagging
            // this node wider than its actual operands would wrongly route
            // it through a backend's wide (long/long long) codegen.
            int elemWidth = widthOf(pointeeOf(lhs->type), widths_);
            Type nativeInt = Type{BaseType::Int, false};
            auto diff = std::make_unique<ir::Expr>();
            diff->kind = ir::ExprKind::Binary;
            diff->line = line;
            diff->op = "-";
            diff->type = nativeInt;
            diff->lhs = std::move(lhs);
            diff->rhs = std::move(rhs);
            if (elemWidth == 1) return diff;  // the raw address difference is already the element count
            auto divisor = std::make_unique<ir::Expr>();
            divisor->kind = ir::ExprKind::IntLit;
            divisor->line = line;
            divisor->type = nativeInt;
            divisor->intValue = elemWidth;
            auto scaled = std::make_unique<ir::Expr>();
            scaled->kind = ir::ExprKind::Binary;
            scaled->line = line;
            scaled->op = "/";
            scaled->type = nativeInt;
            scaled->lhs = std::move(diff);
            scaled->rhs = std::move(divisor);
            return scaled;
        }

        if (rhsPtr && !lhsPtr) {
            if (op == "-") err(line, "cannot subtract a pointer from an int");
            std::swap(lhs, rhs);  // normalize: lhs is always the pointer from here on
        }
        Type ptrType = lhs->type;
        rhs = promote(std::move(rhs), line);
        rhs = scaleStepForPointer(ptrType, std::move(rhs), line);
        auto out = std::make_unique<ir::Expr>();
        out->kind = ir::ExprKind::Binary;
        out->line = line;
        out->op = op;
        out->type = ptrType;
        out->lhs = std::move(lhs);
        out->rhs = std::move(rhs);
        return out;
    }

    // "Wide" means wider than the target's native int. CompoundAssign/
    // CompoundDerefAssign/Ternary reject a wide target: they compute their
    // result in a normal native-width register, and a wide target would
    // need a multi-word instruction sequence per operator per backend that
    // isn't implemented. float/double are exempt even when their own
    // storage width is 8 bytes: a backend that supports them at all computes
    // through the FPU/float-emulation path, not a native-int register, so
    // the "needs a multi-word integer sequence" concern this guards against
    // doesn't apply - a backend with no float support rejects any use of
    // float/double far earlier (see widths_.floatUnits/doubleUnits==0 above).
    bool isWideType(Type t) const {
        if (t.base == BaseType::Float || t.base == BaseType::Double) return false;
        return widthOf(t, widths_) > widthOf(Type{BaseType::Int, false}, widths_);
    }

    void rejectIfWide(Type t, int line, const char *what) {
        // A pointer is always allowed here regardless of its own storage width - this check
        // means "a genuine 'long'/'long long' value", and on a target where a pointer's own
        // width happens to match theirs (e.g. riscv64's 8-byte pointerUnits) rather than an
        // `int`'s, isWideType() alone can't tell the two apart.
        if (isPointer(t)) return;
        if (isWideType(t)) {
            err(line, std::string(what) +
                          " on a 'long'/'long long' target isn't supported yet - only char/short/int/"
                          "pointer (see docs/language.md's own note on this)");
        }
    }

    // 'void *' has no pointee width, so none of ptr+int/ptr-ptr/p++/p--/
    // p+=n is defined on one - the same restriction real C imposes.
    void rejectVoidPointerArith(Type t, int line) {
        if (isPointer(t) && pointeeOf(t).base == BaseType::Void) {
            err(line, "pointer arithmetic on 'void *' is not allowed - cast to a concrete pointer type first");
        }
    }

    // Scales a promoted int-typed step by ptrType's pointee width; shared
    // by ptr+int and CompoundAssign's p+=n/p++/p--.
    ir::ExprPtr scaleStepForPointer(Type ptrType, ir::ExprPtr step, int line) {
        rejectVoidPointerArith(ptrType, line);
        int elemWidth = widthOf(pointeeOf(ptrType), widths_);
        if (elemWidth == 1) return step;
        auto factor = std::make_unique<ir::Expr>();
        factor->kind = ir::ExprKind::IntLit;
        factor->line = line;
        factor->type = step->type;
        factor->intValue = elemWidth;
        auto scaled = std::make_unique<ir::Expr>();
        scaled->kind = ir::ExprKind::Binary;
        scaled->line = line;
        scaled->op = "*";
        scaled->type = step->type;
        scaled->lhs = std::move(step);
        scaled->rhs = std::move(factor);
        return scaled;
    }

    // Builds the rhs for `target <op>= e.rhs`. For a pointer target with
    // +/-, scales the step by pointee width (native-int typed). Converting
    // straight to targetType without promoting first is bit-identical to
    // promoting-then-truncating for +,-,*,&,^,|,<<,>>, so those (and a
    // wide-typed rhs - see below) still take that simpler path; only
    // '/','%' at a sub-int target can differ, since the operation itself
    // (not just its result) changes when the rhs value doesn't survive
    // narrowing to targetType: `unsigned char uc = 200; uc /= -2;` used to
    // narrow -2 to 254 *before* dividing (200/254 = 0) instead of dividing
    // 200/-2 = -100 in the usual-arithmetic-conversion common type and only
    // truncating the quotient back to unsigned char afterward (156) - every
    // backend's own CompoundAssign codegen already does that final
    // truncation unconditionally (e.g. Z80Codegen::narrowAcTo()), so this
    // only has to fix what value the division itself sees.
    ir::ExprPtr buildCompoundRhs(Type targetType, const std::string &op, const Expr &rhsAst, int line) {
        if (isPointer(targetType) && (op == "+" || op == "-")) {
            ir::ExprPtr rhs = promote(buildExpr(rhsAst), line);
            return scaleStepForPointer(targetType, std::move(rhs), line);
        }
        if (op == "/" || op == "%") {
            ir::ExprPtr rhs = promote(buildExpr(rhsAst), line);
            // A wide (long/long long) rhs falls back to the simple path below: nothing in this
            // single-native-word-cell architecture can divide at a wider-than-int width (the
            // 'common' type below would itself be wide), the same gap rejectIfWide already
            // carves out for a wide *target* - converting straight to targetType at least keeps
            // today's existing (if still imperfect for this one rare combination) behavior
            // rather than feeding a wide Convert into code that assumes a single word.
            if (!isWideType(rhs->type)) {
                Type promotedTarget =
                    rank(targetType.base) < rank(BaseType::Int) ? Type{BaseType::Int, false} : targetType;
                Type common = commonType(promotedTarget, rhs->type);
                // Always wraps in an explicit Convert, even when rhs->type already equals
                // `common` (unlike wrapConvert's usual early-return): every backend's own
                // CompoundAssign codegen decides whether to divide/mod unsigned by looking for
                // exactly this Convert node and inspecting its *pre*-conversion operand (see
                // e.g. Z80Codegen's own compoundRhsUnsigned()) - skipping it when the types
                // already match would make that detection silently stop working, re-breaking
                // `int i = -6; i /= 2u;` (needs unsigned division) even though this fix no
                // longer narrows the value early.
                auto conv = std::make_unique<ir::Expr>();
                conv->kind = ir::ExprKind::Convert;
                conv->line = line;
                conv->type = common;
                conv->lhs = std::move(rhs);
                return conv;
            }
            return wrapConvert(std::move(rhs), targetType, line);
        }
        return wrapConvert(buildExpr(rhsAst), targetType, line);
    }

    // A decimal literal's type is the first of its suffix's type and the
    // wider ones after it (int, long, long long, each unsigned when
    // suffixed 'u') that can represent its value on this target. `value`
    // is usually non-negative (an AST IntLit's own token can never be
    // negative - unary minus is always a separate node), but the Unary
    // case below also calls this directly with an already-negated value,
    // so a signed candidate type's own asymmetric range (down to
    // -2^(bits-1), only up to +2^(bits-1)-1) has to be checked properly
    // rather than assuming non-negative.
    Type literalType(long value, Type suffixType) {
        Type t = suffixType;
        while (t.base != BaseType::LongLong) {
            int bits = widthOf(t, widths_) * widths_.unitBits;
            int valueBits = t.isUnsigned ? bits : bits - 1;
            if (valueBits >= 63) break;
            if (value >= 0) {
                if (static_cast<unsigned long>(value) < (1UL << valueBits)) break;
            } else if (!t.isUnsigned && value >= -(1L << valueBits)) {
                break;
            }
            t.base = t.base == BaseType::Int ? BaseType::Long : BaseType::LongLong;
        }
        return t;
    }

    // `allowVoid`: true only for a bare expression statement ("f();"),
    // the one place a void function's call is used for its side effect
    // alone. Every other caller (an operand, an argument, a return value,
    // ...) goes through the default, which rejects it - a void call's
    // non-existent "result" can't be used as a value.
    ir::ExprPtr buildExpr(const Expr &e, bool allowVoid = false) {
        ir::ExprPtr out = buildExprImpl(e);
        if (!allowVoid && out->kind == ir::ExprKind::Call && out->func && out->func->isVoid) {
            err(e.line, "'" + out->func->sourceName + "' returns void - its call can't be used as a value");
        }
        return out;
    }

    // sizeof(expr)'s own operand: measures `e`'s static type without going
    // through buildExpr()'s ordinary by-value rejection of a bare struct/
    // union read (rejectIncompleteByValue's own aggregate check) - sizeof
    // never actually reads the value, just needs its type/width, so a
    // plain variable, array element, member access, or pointer
    // dereference naming a struct/union is fine here even though a real
    // (non-sizeof) read of the same expression would be rejected. Every
    // other expression kind can never statically be aggregate-typed in
    // the first place (arithmetic/call/cast/... results are never struct/
    // union), so it falls back to the ordinary buildExpr() path unchanged.
    Type measureExprType(const Expr &e) {
        if (e.kind == ExprKind::Var) {
            return resolveVar(e.name, e.line)->type;
        }
        if (e.kind == ExprKind::Index) {
            ir::Slot *slot = resolveVar(e.name, e.line);
            // Same `p[i]` vs real-array distinction buildExprImpl's own
            // Index case makes - see its comment there.
            if (slot->arraySize == 0 && isPointer(slot->type)) return pointeeOf(slot->type);
            return slot->type;
        }
        if (e.kind == ExprKind::Unary && e.op == "*") {
            // The operand itself is always a plain pointer value - never an
            // aggregate by construction (it has to be a pointer to be
            // dereferenced at all) - so it's always safe to read normally.
            Type operandType = buildExpr(*e.rhs)->type;
            return isPointer(operandType) ? pointeeOf(operandType) : Type{BaseType::Int, false};
        }
        if (e.kind == ExprKind::MemberAccess) {
            Type memberType;
            buildMemberAddr(e, memberType);
            return memberType;
        }
        return buildExpr(e)->type;
    }

    ir::ExprPtr buildExprImpl(const Expr &e) {
        auto out = std::make_unique<ir::Expr>();
        out->line = e.line;
        switch (e.kind) {
            case ExprKind::IntLit:
                out->kind = ir::ExprKind::IntLit;
                out->intValue = e.intValue;
                out->type = literalType(e.intValue, e.type);
                return out;
            case ExprKind::FloatLit:
                // e.type is Float or Double (BuildAst.cpp tags it from the
                // literal's own 'f'/'F' suffix) - resolveStructType() is
                // this codebase's one central "is this type supported on
                // this target" check (see its own comment), so routing a
                // literal through it here, same as every declared Slot
                // already does, means a float-only program with no
                // variable of that type anywhere still hard-fails.
                out->kind = ir::ExprKind::FloatLit;
                out->floatValue = e.floatValue;
                out->type = resolveStructType(e.type, e.line);
                return out;
            case ExprKind::Var: {
                ir::Slot *slot = resolveVarOrNull(e.name);
                if (!slot) {
                    // Not a variable - a bare function name used as a value (not called)
                    // decays to its own address, the same as an explicit '&name' - see
                    // buildAddressableOperand's own comment - so this has to check
                    // funcByName_ before resolveVar()'s own fallback auto-creates an
                    // external *data* placeholder for a name that's actually a function
                    // (e.g. already `extern`-declared earlier in this file).
                    if (auto fit = funcByName_.find(e.name); fit != funcByName_.end()) {
                        // Func can only ever appear as '&'s own operand (every backend's
                        // genExpr() rejects it standalone - see e.g. STM8Codegen.cpp's own
                        // "should only ever appear as '&'s operand"), so this wraps it in a
                        // real Unary "&" exactly like an explicit '&name' would build.
                        auto func = std::make_unique<ir::Expr>();
                        func->line = e.line;
                        func->kind = ir::ExprKind::Func;
                        func->func = fit->second;
                        out->kind = ir::ExprKind::Unary;
                        out->op = "&";
                        out->type = pointerTo(func->type);
                        out->rhs = std::move(func);
                        return out;
                    }
                    slot = resolveVar(e.name, e.line);
                }
                if (slot->arraySize > 0) {
                    err(e.line, "array '" + e.name + "' used without a subscript - use " + e.name +
                                    "[i], or &" + e.name + " for its address");
                }
                rejectIncompleteByValue(slot->type, e.line, "a struct variable read as a value (not through '.'/'->')");
                out->kind = ir::ExprKind::Var;
                out->slot = slot;
                out->type = slot->type;
                return out;
            }
            case ExprKind::Index: {
                ir::Slot *slot = resolveVar(e.name, e.line);
                if (slot->arraySize == 0 && isPointer(slot->type)) {
                    // `p[i]` is `*(p+i)` for a pointer variable.
                    ir::ExprPtr sum = buildPointerIndexAddr(slot, *e.lhs, e.line);
                    out->kind = ir::ExprKind::Unary;
                    out->op = "*";
                    out->type = pointeeOf(sum->type);
                    rejectIncompleteByValue(out->type, e.line, "a pointer dereference read as a value");
                    out->rhs = std::move(sum);
                    return out;
                }
                rejectIncompleteByValue(slot->type, e.line, "a struct array element read as a value (not through '.')");
                out->kind = ir::ExprKind::Index;
                out->slot = slot;
                out->type = slot->type;
                markIndexedIfExternal(out->slot);
                out->lhs = buildArrayIndexOffset(slot, e, e.line);
                return out;
            }
            case ExprKind::Assign: {
                ir::Slot *slot = resolveVar(e.name, e.line);
                if (e.lhs && slot->arraySize == 0 && isPointer(slot->type)) {
                    // `p[i] = rhs` is `*(p+i) = rhs` - writes through p's
                    // pointee, not p itself, so p's own 'const' (if any)
                    // doesn't apply here (see rejectConstWrite's own comment).
                    ir::ExprPtr sum = buildPointerIndexAddr(slot, *e.lhs, e.line);
                    out->kind = ir::ExprKind::DerefAssign;
                    Type pointee = pointeeOf(sum->type);
                    rejectIncompleteByValue(pointee, e.line, "a whole-struct assignment through a pointer");
                    out->type = pointee;
                    out->lhs = std::move(sum);
                    out->rhs = wrapConvert(buildExpr(*e.rhs), pointee, e.line);
                    return out;
                }
                rejectConstWrite(slot, e.name, e.line);
                out->kind = ir::ExprKind::Assign;
                out->slot = slot;
                if (e.lhs) {
                    markIndexedIfExternal(out->slot);  // arr[i] = ... - e.lhs is the index
                    out->lhs = buildArrayIndexOffset(slot, e, e.line);
                }
                out->type = out->slot->type;
                rejectIncompleteByValue(out->type, e.line, "a whole-struct assignment ('a = b;')");
                out->rhs = wrapConvert(buildExpr(*e.rhs), out->type, e.line);
                return out;
            }
            case ExprKind::CompoundAssign: {
                ir::Slot *slot = resolveVar(e.name, e.line);
                if (e.lhs && slot->arraySize == 0 && isPointer(slot->type)) {
                    // `p[i] op= rhs` (incl. p[i]++/p[i]--) is `*(p+i) op= rhs` -
                    // writes through p's pointee, not p itself (see
                    // rejectConstWrite's own comment).
                    ir::ExprPtr sum = buildPointerIndexAddr(slot, *e.lhs, e.line);
                    out->kind = ir::ExprKind::CompoundDerefAssign;
                    Type pointee = pointeeOf(sum->type);
                    rejectIncompleteByValue(pointee, e.line, "a compound assignment through a pointer to struct");
                    out->type = pointee;
                    out->op = e.op;
                    out->yieldOld = e.yieldOld;
                    out->lhs = std::move(sum);
                    rejectIfWide(out->type, e.line, "compound assignment/'++'/'--'");
                    out->rhs = buildCompoundRhs(pointee, e.op, *e.rhs, e.line);
                    return out;
                }
                rejectConstWrite(slot, e.name, e.line);
                out->kind = ir::ExprKind::CompoundAssign;
                out->slot = slot;
                out->op = e.op;
                out->yieldOld = e.yieldOld;
                if (e.lhs) {
                    markIndexedIfExternal(out->slot);  // arr[i] op= ... - e.lhs is the index
                    out->lhs = buildArrayIndexOffset(slot, e, e.line);
                }
                out->type = out->slot->type;
                rejectIncompleteByValue(out->type, e.line, "a compound assignment on a struct");
                rejectIfWide(out->type, e.line, "compound assignment/'++'/'--'");
                out->rhs = buildCompoundRhs(out->type, e.op, *e.rhs, e.line);
                return out;
            }
            case ExprKind::CompoundDerefAssign: {
                out->kind = ir::ExprKind::CompoundDerefAssign;
                out->op = e.op;
                out->yieldOld = e.yieldOld;
                out->lhs = buildExpr(*e.lhs);
                Type pointee =
                    isPointer(out->lhs->type) ? pointeeOf(out->lhs->type) : Type{BaseType::Int, false};
                rejectIncompleteByValue(pointee, e.line, "a compound assignment through a pointer to struct");
                out->type = pointee;
                rejectIfWide(out->type, e.line, "compound assignment/'++'/'--'");
                out->rhs = buildCompoundRhs(pointee, e.op, *e.rhs, e.line);
                return out;
            }
            case ExprKind::DerefAssign: {
                out->kind = ir::ExprKind::DerefAssign;
                out->lhs = buildExpr(*e.lhs);
                if (isPointer(out->lhs->type)) {
                    Type pointee = pointeeOf(out->lhs->type);
                    rejectIncompleteByValue(pointee, e.line, "a whole-struct assignment through a pointer");
                    out->type = pointee;
                    out->rhs = wrapConvert(buildExpr(*e.rhs), pointee, e.line);
                } else {
                    // A plain int used as an untyped address writes a full
                    // native word.
                    out->type = Type{BaseType::Int, false};
                    out->rhs = buildExpr(*e.rhs);
                }
                return out;
            }
            case ExprKind::MemberAccess: {
                Type memberType;
                ir::ExprPtr addr = buildMemberAddr(e, memberType);
                if (isAggregateValue(memberType)) {
                    err(e.line, "can't read '" + e.name + "' by value - it's a " +
                                     aggregateKeyword(memberType.base) + "; access its own fields instead");
                }
                out->kind = ir::ExprKind::Unary;
                out->op = "*";
                out->type = memberType;
                out->rhs = std::move(addr);
                return out;
            }
            case ExprKind::MemberAssign: {
                Type memberType;
                ir::ExprPtr addr = buildMemberAddr(e, memberType);
                if (isAggregateValue(memberType)) {
                    err(e.line, "can't assign to '" + e.name + "' as a whole - it's a " +
                                     aggregateKeyword(memberType.base) + "; set its own fields instead");
                }
                out->kind = ir::ExprKind::DerefAssign;
                out->type = memberType;
                out->lhs = std::move(addr);
                out->rhs = wrapConvert(buildExpr(*e.rhs), memberType, e.line);
                return out;
            }
            case ExprKind::CompoundMemberAssign: {
                Type memberType;
                ir::ExprPtr addr = buildMemberAddr(e, memberType);
                if (isAggregateValue(memberType)) {
                    err(e.line, "can't compound-assign to '" + e.name + "' as a whole - it's a " +
                                     aggregateKeyword(memberType.base) + "; operate on its own fields instead");
                }
                out->kind = ir::ExprKind::CompoundDerefAssign;
                out->type = memberType;
                out->op = e.op;
                out->yieldOld = e.yieldOld;
                out->lhs = std::move(addr);
                rejectIfWide(out->type, e.line, "compound assignment/'++'/'--'");
                out->rhs = buildCompoundRhs(memberType, e.op, *e.rhs, e.line);
                return out;
            }
            case ExprKind::Unary: {
                out->kind = ir::ExprKind::Unary;
                out->op = e.op;
                if (e.op == "&") {
                    // `&p[i]` on a pointer variable is `p+i` itself, not a
                    // further address-of (unlike &arr[i] for a real array).
                    if (e.rhs->kind == ExprKind::Index) {
                        if (ir::Slot *slot = resolveVar(e.rhs->name, e.rhs->line);
                            slot->arraySize == 0 && isPointer(slot->type)) {
                            return buildPointerIndexAddr(slot, *e.rhs->lhs, e.line);
                        }
                    }
                    // `&base.name`/`&base->name` (any depth of chaining,
                    // e.g. `&from->ctx.a` - buildMemberAddr recurses into
                    // its own base via addressableStructValue, same as a
                    // plain '.'/'->' read does) is the member's own byte
                    // address, already computed by buildMemberAddr as a
                    // char*-typed expression - exactly like &p[i] above,
                    // this is already an address, not a value to take the
                    // address of, so it's returned directly rather than
                    // wrapped in another Unary "&".
                    if (e.rhs->kind == ExprKind::MemberAccess) {
                        Type memberType;
                        ir::ExprPtr addr = buildMemberAddr(*e.rhs, memberType);
                        return wrapConvert(std::move(addr), pointerTo(memberType), e.line);
                    }
                    out->rhs = buildAddressableOperand(*e.rhs);
                    out->type = pointerTo(out->rhs->type);
                    return out;
                }
                // `-<literal>`: size the literal's type from its real,
                // negated value directly, not from its positive magnitude
                // first. `literalType()` sizes a value against each
                // candidate type's own signed range, which is asymmetric
                // (an N-bit two's complement type holds down to -2^(N-1)
                // but only up to +2^(N-1)-1) - a magnitude of exactly
                // 2^(N-1) (e.g. 131072 on this project's 18-bit pdp7
                // `int`) doesn't fit as a positive N-bit value, so sizing
                // it unnegated widens to the next type, even though its
                // true negation is that type's own legal minimum and fits
                // perfectly. ConstantFolding.cpp later collapses
                // `Unary(-, IntLit)` into a plain IntLit anyway but keeps
                // whatever type this build step already gave it, so this
                // has to be the one place that gets it right.
                if (e.op == "-" && e.rhs->kind == ExprKind::IntLit) {
                    out->kind = ir::ExprKind::IntLit;
                    out->intValue = -e.rhs->intValue;
                    out->type = literalType(out->intValue, e.rhs->type);
                    return out;
                }
                ir::ExprPtr operand = buildExpr(*e.rhs);
                if (e.op == "*") {
                    // A plain int used as an untyped address reads a full
                    // native word.
                    out->type =
                        isPointer(operand->type) ? pointeeOf(operand->type) : Type{BaseType::Int, false};
                    rejectIncompleteByValue(out->type, e.line, "a plain pointer dereference ('*p') read as a value");
                    out->rhs = std::move(operand);
                    return out;
                }
                if (e.op == "!") {
                    out->type = Type{BaseType::Int, false};
                    out->rhs = std::move(operand);
                    return out;
                }
                // '-' or '~': ordinary integer promotion.
                operand = promote(std::move(operand), e.line);
                out->type = operand->type;
                out->rhs = std::move(operand);
                return out;
            }
            case ExprKind::Binary: {
                ir::ExprPtr lhs = buildExpr(*e.lhs);
                ir::ExprPtr rhs = buildExpr(*e.rhs);
                if (e.op == "&&" || e.op == "||") {
                    // Truth-testing is width-independent; no conversion needed.
                    out->kind = ir::ExprKind::Binary;
                    out->op = e.op;
                    out->type = Type{BaseType::Int, false};
                    out->lhs = std::move(lhs);
                    out->rhs = std::move(rhs);
                    return out;
                }
                if (isPointer(lhs->type) || isPointer(rhs->type)) {
                    return buildPointerBinary(e.op, std::move(lhs), std::move(rhs), e.line);
                }
                out->kind = ir::ExprKind::Binary;
                out->op = e.op;
                if (e.op == "<<" || e.op == ">>") {
                    // rhs promotes for its own evaluation but never affects
                    // the result type.
                    lhs = promote(std::move(lhs), e.line);
                    rhs = promote(std::move(rhs), e.line);
                    out->type = lhs->type;
                    out->lhs = std::move(lhs);
                    out->rhs = std::move(rhs);
                    return out;
                }
                lhs = promote(std::move(lhs), e.line);
                rhs = promote(std::move(rhs), e.line);
                bool isComparison = e.op == "==" || e.op == "!=" || e.op == "<" || e.op == "<=" || e.op == ">" ||
                                     e.op == ">=";
                // A comparison between two already-constant operands (e.g.
                // two sizeofs) is folded here so its result's width never
                // depends on a wide (long/long long) comparison some
                // backends can't actually emit.
                if (isComparison && lhs->kind == ir::ExprKind::IntLit && rhs->kind == ir::ExprKind::IntLit) {
                    long a = lhs->intValue, b = rhs->intValue;
                    long result = 0;
                    if (e.op == "==") result = (a == b) ? 1 : 0;
                    else if (e.op == "!=") result = (a != b) ? 1 : 0;
                    else if (e.op == "<") result = (a < b) ? 1 : 0;
                    else if (e.op == "<=") result = (a <= b) ? 1 : 0;
                    else if (e.op == ">") result = (a > b) ? 1 : 0;
                    else result = (a >= b) ? 1 : 0;
                    out->kind = ir::ExprKind::IntLit;
                    out->intValue = result;
                    out->type = Type{BaseType::Int, false};
                    return out;
                }
                Type common = commonType(lhs->type, rhs->type);
                lhs = wrapConvert(std::move(lhs), common, e.line);
                rhs = wrapConvert(std::move(rhs), common, e.line);
                out->lhs = std::move(lhs);
                out->rhs = std::move(rhs);
                if (isComparison) {
                    // Compares at `common` (codegen reads .isUnsigned to
                    // pick signed/unsigned), result is always int 0/1.
                    out->type = Type{BaseType::Int, false};
                } else {
                    out->type = common;
                }
                return out;
            }
            case ExprKind::Ternary: {
                out->kind = ir::ExprKind::Ternary;
                out->lhs = buildExpr(*e.lhs);  // condition - width-independent, no conversion needed
                ir::ExprPtr thenE = buildExpr(*e.rhs);
                ir::ExprPtr elseE = buildExpr(*e.elseExpr);
                bool thenPtr = isPointer(thenE->type);
                bool elsePtr = isPointer(elseE->type);
                if (thenPtr || elsePtr) {
                    // The pointer branch decides the result type; the other
                    // branch converts only if it's also a pointer.
                    out->type = thenPtr ? thenE->type : elseE->type;
                    if (thenPtr && elsePtr) elseE = wrapConvert(std::move(elseE), out->type, e.line);
                    else if (!thenPtr && elsePtr) thenE = wrapConvert(std::move(thenE), out->type, e.line);
                } else {
                    thenE = promote(std::move(thenE), e.line);
                    elseE = promote(std::move(elseE), e.line);
                    out->type = commonType(thenE->type, elseE->type);
                    thenE = wrapConvert(std::move(thenE), out->type, e.line);
                    elseE = wrapConvert(std::move(elseE), out->type, e.line);
                }
                rejectIfWide(out->type, e.line, "the ternary operator");
                out->rhs = std::move(thenE);
                out->elseExpr = std::move(elseE);
                return out;
            }
            case ExprKind::Call: {
                if (e.name == "_ion" || e.name == "_iof") {
                    if (!e.args.empty()) err(e.line, e.name + "() takes no arguments");
                    out->kind = ir::ExprKind::Intrinsic;
                    out->op = e.name.substr(1);  // "ion" or "iof"
                    out->type = Type{BaseType::Int, false};
                    return out;
                }
                out->kind = ir::ExprKind::Call;
                out->func = resolveFunc(e.name, e.args.size(), e.line);
                for (size_t i = 0; i < e.args.size(); i++) {
                    ir::ExprPtr arg = buildExpr(*e.args[i]);
                    // An external function without an `extern` prototype has
                    // no parameter list to convert against; its argument type
                    // passes through.
                    if (!out->func->isExternal) {
                        arg = wrapConvert(std::move(arg), out->func->params[i]->type, e.line);
                    } else if (out->func->hasPrototype) {
                        arg = wrapConvert(std::move(arg), out->func->prototypeParams[i], e.line);
                    }
                    out->args.push_back(std::move(arg));
                }
                out->type = out->func->isExternal && !out->func->hasPrototype ? Type{BaseType::Int, false}
                                                                               : out->func->returnType;
                return out;
            }
            case ExprKind::CallPtr:
                // No callee is known at compile time, so there's no
                // declared parameter list to convert an argument against
                // (same passthrough as an unprototyped external call's own
                // arguments just above - see that case's own comment) and
                // no signature for a real return type (stays plain int).
                // Pushing an argument through a computed call needs a
                // backend whose own genCallPtr() pushes e.args the same
                // way genCall() pushes a direct call's - not yet every
                // backend's (see Type.h's own TypeWidths::
                // supportsCallPtrArgs comment); one that hasn't is a loud
                // compile error here, not a silent miscompile.
                if (!e.args.empty() && !widths_.supportsCallPtrArgs) {
                    err(e.line, "a call through a computed function address ((expr)(...)) can't take "
                                 "arguments on this target yet - its own codegen hasn't been taught to pass "
                                 "them through an indirect call; only a 0-argument (expr)() is supported here");
                }
                out->kind = ir::ExprKind::CallPtr;
                out->type = Type{BaseType::Int, false};
                out->lhs = buildExpr(*e.lhs);
                for (const auto &a : e.args) out->args.push_back(buildExpr(*a));
                return out;
            case ExprKind::Cast: {
                ir::ExprPtr inner = buildExpr(*e.rhs);
                Type target = resolveStructType(e.type, e.line);
                rejectIncompleteByValue(target, e.line, "a cast target type");
                warnRiskyCast(inner->type, target, e.line, widths_);
                return wrapConvert(std::move(inner), target, e.line);
            }
            case ExprKind::Sizeof: {
                // sizeof(expr) builds expr only to learn its static type
                // (still raising any unrelated semantic error) and discards
                // it; only `.type` is kept - see measureExprType()'s own
                // comment for why that's not simply buildExpr(*e.rhs).
                Type measured = e.sizeofIsType ? resolveStructType(e.type, e.line) : measureExprType(*e.rhs);
                out->kind = ir::ExprKind::IntLit;
                out->type = Type{BaseType::Long, true};
                out->intValue = widthOf(measured, widths_);
                return out;
            }
            case ExprKind::StringLit: {
                // Lowers to a synthetic anonymous global char array (bytes
                // plus trailing NUL) and takes its address, same as
                // &arrayName for a declared array. Each occurrence gets its
                // own global; no string pooling. The global has internal linkage, named like a
                // 'static' one, so separately compiled objects' literals never collide.
                ir::Slot *slot = allocSlot(ir::SlotKind::Global,
                                            mangleStaticName(currentSourceFile_,
                                                             "__strlit" + std::to_string(nextStringLitId_++)),
                                            static_cast<int>(e.name.size()) + 1);
                slot->isStatic = true;
                slot->type = Type{BaseType::Char, false};
                slot->sourceFile = currentSourceFile_;
                slot->arrayInit.reserve(slot->arraySize);
                for (unsigned char ch : e.name) {
                    ir::ArrayInitElem elem;
                    elem.value = ch;
                    slot->arrayInit.push_back(elem);
                }
                slot->arrayInit.push_back(ir::ArrayInitElem{});  // trailing NUL

                auto arrVar = std::make_unique<ir::Expr>();
                arrVar->kind = ir::ExprKind::Var;
                arrVar->line = e.line;
                arrVar->slot = slot;
                arrVar->type = slot->type;

                out->kind = ir::ExprKind::Unary;
                out->op = "&";
                out->type = pointerTo(slot->type);
                out->rhs = std::move(arrVar);
                return out;
            }
        }
        err(e.line, "internal: unhandled expr kind");
    }

    // Pre-pass over a function body, run before buildStmt(), so every
    // `goto` (forward or backward) resolves against a complete label table
    // regardless of build order. Labels have function scope in real C (not
    // block scope), so this recurses into every nested statement, not just
    // the top-level block.
    void collectLabels(const Stmt *s) {
        if (!s) return;
        switch (s->kind) {
            case StmtKind::Block:
                for (const auto &child : s->body) collectLabels(child.get());
                return;
            case StmtKind::If:
                collectLabels(s->thenStmt.get());
                collectLabels(s->elseStmt.get());
                return;
            case StmtKind::While:
                collectLabels(s->loopBody.get());
                collectLabels(s->postStmt.get());
                return;
            case StmtKind::Switch:
                for (const auto &c : s->cases) {
                    for (const auto &child : c.body) collectLabels(child.get());
                }
                return;
            case StmtKind::Label:
                if (currentFunctionLabels_.count(s->declName)) {
                    err(s->line, "duplicate label '" + s->declName + "'");
                }
                currentFunctionLabels_[s->declName] = nextLabelId_++;
                collectLabels(s->thenStmt.get());
                return;
            case StmtKind::Return:
            case StmtKind::Break:
            case StmtKind::Continue:
            case StmtKind::Goto:
            case StmtKind::LocalDecl:
            case StmtKind::ExprStmt:
            case StmtKind::Empty:
            case StmtKind::Asm:
                return;
        }
    }

    ir::StmtPtr buildStmt(const Stmt &s) {
        auto out = std::make_unique<ir::Stmt>();
        out->line = s.line;
        switch (s.kind) {
            case StmtKind::Block: {
                out->kind = ir::StmtKind::Block;
                // A declarator-group block (`int a, b;`) isn't a real C
                // scope - see AST.h's Stmt::isDeclGroup - so each
                // declarator must register into whichever scope is
                // already active, visible to whatever follows this
                // statement in the real enclosing block.
                if (!s.isDeclGroup) pushScope();
                for (const auto &child : s.body) out->body.push_back(buildStmt(*child));
                if (!s.isDeclGroup) popScope();
                return out;
            }
            case StmtKind::If:
                out->kind = ir::StmtKind::If;
                out->cond = buildExpr(*s.cond);
                out->thenStmt = buildStmt(*s.thenStmt);
                if (s.elseStmt) out->elseStmt = buildStmt(*s.elseStmt);
                return out;
            case StmtKind::While: {
                out->kind = ir::StmtKind::While;
                out->cond = buildExpr(*s.cond);
                ++loopDepth_;
                breakTargets_.push_back(-1);  // -1: let codegen's own loop-break-label stack resolve it
                out->loopBody = buildStmt(*s.loopBody);
                breakTargets_.pop_back();
                if (s.postStmt) out->postStmt = buildStmt(*s.postStmt);
                --loopDepth_;
                return out;
            }
            case StmtKind::Switch:
                return buildSwitch(s);
            case StmtKind::Return:
                out->kind = ir::StmtKind::Return;
                if (s.initOrReturnOrExpr) {
                    if (currentFunctionIsVoid_) {
                        err(s.line, "a function returning void cannot 'return' a value");
                    }
                    out->initOrReturnOrExpr = wrapConvert(buildExpr(*s.initOrReturnOrExpr), currentReturnType_, s.line);
                }
                return out;
            case StmtKind::Break:
                if (breakTargets_.empty()) err(s.line, "'break' statement not inside a loop or switch");
                if (breakTargets_.back() >= 0) {
                    // Inside a switch (and not inside a further-nested loop,
                    // which would have pushed its own -1 on top): jump
                    // straight past it, rather than falling into codegen's
                    // generic Break handling, which only knows how to target
                    // the nearest enclosing *loop*.
                    out->kind = ir::StmtKind::Goto;
                    out->labelId = breakTargets_.back();
                } else {
                    out->kind = ir::StmtKind::Break;
                }
                return out;
            case StmtKind::Continue:
                // Deliberately keyed on loopDepth_ alone, not breakTargets_:
                // `continue` always means the nearest enclosing *loop*, even
                // from inside a switch nested in one (real C semantics) -
                // switch contributes no continue target of its own.
                if (loopDepth_ == 0) err(s.line, "'continue' statement not inside a loop");
                out->kind = ir::StmtKind::Continue;
                return out;
            case StmtKind::LocalDecl: {
                if (s.isStatic) {
                    // A 'static' local has the same storage as a Global (one
                    // persistent location, initialized once at program start
                    // rather than on every call) - it's just not reachable by
                    // name outside this function. Reuse a Global Slot
                    // outright rather than adding a fourth SlotKind: every
                    // backend's Global-storage emission already handles it
                    // with no further change, as long as the name is unique
                    // and `declareLocal` below still keys it under the
                    // short, unqualified source name for ordinary scope
                    // resolution inside this function.
                    std::string mangled = mangleStaticName(
                        currentSourceFile_,
                        currentFunctionName_ + "_" + s.declName + "_" + std::to_string(nextStaticLocalId_++));
                    ir::Slot *slot = allocSlot(ir::SlotKind::Global, mangled, s.arraySize, s.arrayDims);
                    slot->type = resolveStructType(s.type, s.line);
                    slot->isStatic = true;
                    slot->isConst = s.isConst;
                    slot->isVolatile = s.isVolatile;
                    slot->sourceFile = currentSourceFile_;
                    if (isAggregateValue(slot->type) && s.arraySize > 0) {
                        err(s.line, "an array of '" + std::string(aggregateKeyword(slot->type.base)) + " " +
                                         slot->type.structTag + "' isn't supported yet as a 'static' local (only "
                                         "a single " + aggregateKeyword(slot->type.base) +
                                         " variable is) - see docs/language.md's \"Structs\"/\"Unions\" sections");
                    }
                    if (s.arraySize > 0) {
                        slot->arrayInit = resolveArrayInit(s.arrayInit, slot->type, s.line);
                    } else if (s.initOrReturnOrExpr) {
                        // Grammar restricts a 'static' local's scalar initializer to a plain
                        // (optionally negated) literal - see CParser.g4's staticLocalDecl - so
                        // this is always an already-built IntLit or FloatLit, never a runtime
                        // expr to evaluate on every call. The literal's own kind doesn't have to
                        // match the declared type any more than in a general expr ('double x =
                        // 5;' is an ordinary implicit conversion) - see the matching Global
                        // coercion above for why both directions are handled here.
                        slot->hasInit = true;
                        bool litIsFloat = s.initOrReturnOrExpr->kind == ExprKind::FloatLit;
                        bool slotIsFloat = slot->type.base == BaseType::Float || slot->type.base == BaseType::Double;
                        if (slotIsFloat) {
                            slot->floatInitValue = litIsFloat ? s.initOrReturnOrExpr->floatValue
                                                               : static_cast<double>(s.initOrReturnOrExpr->intValue);
                        } else {
                            slot->initValue = litIsFloat ? static_cast<long>(s.initOrReturnOrExpr->floatValue)
                                                          : s.initOrReturnOrExpr->intValue;
                        }
                    }
                    declareLocal(s.declName, slot, s.line);
                    out->kind = ir::StmtKind::Empty;
                    out->declSlot = slot;
                    return out;
                }
                out->kind = ir::StmtKind::LocalDecl;
                ir::Slot *slot = allocSlot(ir::SlotKind::Local, s.declName, s.arraySize, s.arrayDims);
                slot->type = resolveStructType(s.type, s.line);
                slot->isConst = s.isConst;
                slot->isRegister = s.isRegister;
                slot->isVolatile = s.isVolatile;
                if (isAggregateValue(slot->type)) {
                    // A struct local (scalar or array) starts uninitialized,
                    // same as any other local with no initializer - skip
                    // resolveArrayInit's generic literal-list handling
                    // entirely (it assumes one scalar value per array
                    // element, at the element's own width, which doesn't
                    // apply to a struct element). Fields are set via '.'/
                    // '->' assignment after declaration instead.
                    if (s.initOrReturnOrExpr) {
                        err(s.line, "a " + std::string(aggregateKeyword(slot->type.base)) +
                                         " local can't have an initializer yet - set its fields after "
                                         "declaration instead");
                    }
                } else {
                    slot->arrayInit = resolveArrayInit(s.arrayInit, slot->type, s.line);
                }
                declareLocal(s.declName, slot, s.line);
                out->declSlot = slot;
                if (s.arraySize == 0 && s.initOrReturnOrExpr) {
                    out->initOrReturnOrExpr = wrapConvert(buildExpr(*s.initOrReturnOrExpr), slot->type, s.line);
                }
                return out;
            }
            case StmtKind::ExprStmt:
                out->kind = ir::StmtKind::ExprStmt;
                out->initOrReturnOrExpr = buildExpr(*s.initOrReturnOrExpr, /*allowVoid=*/true);
                return out;
            case StmtKind::Empty:
                out->kind = ir::StmtKind::Empty;
                return out;
            case StmtKind::Asm:
                out->kind = ir::StmtKind::Asm;
                out->asmText = s.asmText;
                return out;
            case StmtKind::Label: {
                // Wraps the marker and its one attached statement in a
                // Block, but WITHOUT pushScope()/popScope() (unlike a real
                // source-level Block) - a label doesn't open a new scope in
                // real C, so a LocalDecl under `thenStmt` must register
                // into whichever scope is already active here, visible to
                // whatever follows this Label in the real enclosing block.
                out->kind = ir::StmtKind::Block;
                auto marker = std::make_unique<ir::Stmt>();
                marker->kind = ir::StmtKind::Label;
                marker->line = s.line;
                marker->labelId = currentFunctionLabels_.at(s.declName);
                out->body.push_back(std::move(marker));
                if (s.thenStmt) out->body.push_back(buildStmt(*s.thenStmt));
                return out;
            }
            case StmtKind::Goto: {
                auto it = currentFunctionLabels_.find(s.declName);
                if (it == currentFunctionLabels_.end()) {
                    err(s.line, "'goto' to undefined label '" + s.declName + "'");
                }
                out->kind = ir::StmtKind::Goto;
                out->labelId = it->second;
                return out;
            }
        }
        err(s.line, "internal: unhandled stmt kind");
    }

    // Desugars `switch (expr) { case C1: B1 case C2: B2 default: B3 }` into
    // (pseudo-code, using the new Label/Goto-only IR primitives - see
    // IR.h's own comment on why they exist only for this):
    //   { tmp = expr;
    //     if (tmp == C1) goto L1;
    //     if (tmp == C2) goto L2;
    //     goto Ldefault;        // or Lend, if there's no `default`
    //     L1: B1
    //     L2: B2
    //     Ldefault: B3
    //     Lend: }
    // `tmp` makes `expr` evaluate exactly once, same as real C, regardless
    // of how many cases compare against it. Real fallthrough is simply not
    // injecting a jump between one case's body and the next's label - the
    // comparisons dispatch INTO the sequence, never between cases within
    // it. `break` inside the switch (but not inside a further-nested loop)
    // becomes a Goto Lend - see buildStmt's own Break case and
    // breakTargets_'s comment.
    ir::StmtPtr buildSwitch(const Stmt &s) {
        auto out = std::make_unique<ir::Stmt>();
        out->kind = ir::StmtKind::Block;
        out->line = s.line;
        pushScope();

        ir::ExprPtr controlExpr = buildExpr(*s.cond);
        ir::Slot *tempSlot = allocSlot(ir::SlotKind::Local, "__switch" + std::to_string(nextLabelId_));
        tempSlot->type = controlExpr->type;

        auto tempDecl = std::make_unique<ir::Stmt>();
        tempDecl->kind = ir::StmtKind::LocalDecl;
        tempDecl->line = s.line;
        tempDecl->declSlot = tempSlot;
        tempDecl->initOrReturnOrExpr = std::move(controlExpr);
        out->body.push_back(std::move(tempDecl));

        std::vector<int> caseLabels(s.cases.size());
        int defaultIndex = -1;
        for (size_t i = 0; i < s.cases.size(); i++) {
            caseLabels[i] = nextLabelId_++;
            if (s.cases[i].isDefault) defaultIndex = static_cast<int>(i);
        }
        int endLabel = nextLabelId_++;

        for (size_t i = 0; i < s.cases.size(); i++) {
            if (s.cases[i].isDefault) continue;

            auto tempVar = std::make_unique<ir::Expr>();
            tempVar->kind = ir::ExprKind::Var;
            tempVar->type = tempSlot->type;
            tempVar->slot = tempSlot;

            auto caseLit = std::make_unique<ir::Expr>();
            caseLit->kind = ir::ExprKind::IntLit;
            caseLit->intValue = s.cases[i].value;
            caseLit->type = tempSlot->type;

            ir::ExprPtr lhs = promote(std::move(tempVar), s.line);
            ir::ExprPtr rhs = promote(std::move(caseLit), s.line);
            Type common = commonType(lhs->type, rhs->type);
            lhs = wrapConvert(std::move(lhs), common, s.line);
            rhs = wrapConvert(std::move(rhs), common, s.line);

            auto cmp = std::make_unique<ir::Expr>();
            cmp->kind = ir::ExprKind::Binary;
            cmp->op = "==";
            cmp->type = Type{BaseType::Int, false};
            cmp->lhs = std::move(lhs);
            cmp->rhs = std::move(rhs);

            auto gotoCase = std::make_unique<ir::Stmt>();
            gotoCase->kind = ir::StmtKind::Goto;
            gotoCase->line = s.line;
            gotoCase->labelId = caseLabels[i];

            auto ifStmt = std::make_unique<ir::Stmt>();
            ifStmt->kind = ir::StmtKind::If;
            ifStmt->line = s.line;
            ifStmt->cond = std::move(cmp);
            ifStmt->thenStmt = std::move(gotoCase);
            out->body.push_back(std::move(ifStmt));
        }

        auto gotoDefaultOrEnd = std::make_unique<ir::Stmt>();
        gotoDefaultOrEnd->kind = ir::StmtKind::Goto;
        gotoDefaultOrEnd->line = s.line;
        gotoDefaultOrEnd->labelId = defaultIndex >= 0 ? caseLabels[defaultIndex] : endLabel;
        out->body.push_back(std::move(gotoDefaultOrEnd));

        breakTargets_.push_back(endLabel);
        for (size_t i = 0; i < s.cases.size(); i++) {
            auto label = std::make_unique<ir::Stmt>();
            label->kind = ir::StmtKind::Label;
            label->line = s.line;
            label->labelId = caseLabels[i];
            out->body.push_back(std::move(label));
            for (const auto &stmt : s.cases[i].body) out->body.push_back(buildStmt(*stmt));
        }
        breakTargets_.pop_back();

        auto endLabelStmt = std::make_unique<ir::Stmt>();
        endLabelStmt->kind = ir::StmtKind::Label;
        endLabelStmt->line = s.line;
        endLabelStmt->labelId = endLabel;
        out->body.push_back(std::move(endLabelStmt));

        popScope();
        return out;
    }

    ir::Program prog_;
    std::unordered_map<std::string, ir::Slot *> globalByName_;
    std::unordered_map<std::string, ir::Function *> funcByName_;
    std::vector<std::unordered_map<std::string, ir::Slot *>> scopes_;
    int nextSlotId_ = 0;
    int nextFuncId_ = 0;
    int nextStringLitId_ = 0;  // ExprKind::StringLit's own synthetic globals - see buildExpr's own case
    bool allowExternal_ = false;
    bool verbose_ = false;
    int loopDepth_ = 0;  // >0 while building a While's own loopBody/postStmt - see Break/Continue
    // What a bare `break` currently resolves to, innermost last: -1 for a
    // loop (deferred to codegen's own per-backend loop-break-label stack,
    // unchanged from before `switch` existed), or a switch's own Lend
    // labelId - see buildStmt's Break case and buildSwitch.
    std::vector<int> breakTargets_;
    int nextLabelId_ = 0;  // ir::Stmt::labelId's own counter - see buildSwitch
    // name -> labelId for the function currently being built - see
    // collectLabels(). User `goto`/labels have function scope (not block
    // scope, unlike a C++ variable), so this is reset once per function,
    // not pushed/popped per block the way scopes_ is.
    std::unordered_map<std::string, int> currentFunctionLabels_;
    TypeWidths widths_{};
    Type currentReturnType_;  // the function currently being built - see StmtKind::Return
    bool currentFunctionIsVoid_ = false;  // the function currently being built returns no value
    std::string currentFunctionName_;  // ditto - used to mangle a 'static' local's own Global slot name
    int nextStaticLocalId_ = 0;  // ditto - disambiguates two same-named 'static' locals in one function
    std::string currentSourceFile_;  // ditto - stamped onto a StringLit's own synthetic global
    // tag -> resolved layout, for this compile only - see registerStructs()/resolveStructType().
    std::unordered_map<std::string, StructLayout> structsByTag_;
    // A file-scope 'static' global/function's plain C name, recorded at the
    // point mangleStaticName() overwrites sourceName - see finalizeStaticLabels().
    std::unordered_map<ir::Slot *, std::string> staticGlobalPlainNames_;
    std::unordered_map<ir::Function *, std::string> staticFuncPlainNames_;
};

}  // namespace

ir::Program buildIR(const Program &prog, const TypeWidths &widths, bool allowExternal, bool verbose) {
    Builder b(allowExternal, widths, verbose);
    return b.build(prog);
}

void recomputeFrameLayout(ir::Program &prog, const TypeWidths &widths) {
    int reserved = widthOf(Type{BaseType::Int, false}, widths);
    for (auto &fb : prog.functionBodies) {
        fb.func->frameSize = alignUp(assignFrameOffsets(fb.body.get(), reserved, widths), reserved) - reserved;
    }
}

}  // namespace rcc
