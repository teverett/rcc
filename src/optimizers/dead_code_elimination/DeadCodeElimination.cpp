#include "optimizers/dead_code_elimination/DeadCodeElimination.h"

#include <algorithm>
#include <iostream>
#include <unordered_set>
#include <vector>

namespace rcc {

namespace {

void collectExprSlots(const ir::Expr *e, std::unordered_set<ir::Slot *> &used) {
    if (!e) return;
    if (e->slot) used.insert(e->slot);
    collectExprSlots(e->lhs.get(), used);
    collectExprSlots(e->rhs.get(), used);
    for (const auto &arg : e->args) collectExprSlots(arg.get(), used);
}

// Gathers every LocalDecl's own slot in the function, regardless of use -
// the candidate set an asm {} block's raw text gets checked against (see
// collectStmtSlots's own Asm case).
void collectLocalDeclSlots(const ir::Stmt *s, std::vector<ir::Slot *> &decls) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block:
            for (const auto &child : s->body) collectLocalDeclSlots(child.get(), decls);
            return;
        case ir::StmtKind::If:
            collectLocalDeclSlots(s->thenStmt.get(), decls);
            collectLocalDeclSlots(s->elseStmt.get(), decls);
            return;
        case ir::StmtKind::While:
            collectLocalDeclSlots(s->loopBody.get(), decls);
            collectLocalDeclSlots(s->postStmt.get(), decls);
            return;
        case ir::StmtKind::LocalDecl:
            decls.push_back(s->declSlot);
            return;
        default:
            return;
    }
}

// asm{} text is opaque target-specific assembly, not parsed as C, so there's
// no precise way to tell "a label referencing this local" from an unrelated
// identifier. A substring check against the local's own name errs
// conservatively: it can only ever keep a local alive that asm{} doesn't
// really touch, never discard one that does (same reasoning as
// UnusedGlobalElimination's own markAsmReferencedGlobals).
void markAsmReferencedLocals(const std::string &asmText, const std::vector<ir::Slot *> &localSlots,
                               std::unordered_set<ir::Slot *> &used) {
    for (ir::Slot *slot : localSlots) {
        if (!slot || slot->sourceName.empty()) continue;
        if (asmText.find(slot->sourceName) != std::string::npos) used.insert(slot);
    }
}

// LocalDecl's own declSlot field is excluded (a declaration isn't a use);
// any other appearance (read, write, index base, &-taken) counts.
void collectStmtSlots(const ir::Stmt *s, const std::vector<ir::Slot *> &localSlots,
                       std::unordered_set<ir::Slot *> &used) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block:
            for (const auto &child : s->body) collectStmtSlots(child.get(), localSlots, used);
            return;
        case ir::StmtKind::If:
            collectExprSlots(s->cond.get(), used);
            collectStmtSlots(s->thenStmt.get(), localSlots, used);
            collectStmtSlots(s->elseStmt.get(), localSlots, used);
            return;
        case ir::StmtKind::While:
            collectExprSlots(s->cond.get(), used);
            collectStmtSlots(s->loopBody.get(), localSlots, used);
            collectStmtSlots(s->postStmt.get(), localSlots, used);
            return;
        case ir::StmtKind::Return:
        case ir::StmtKind::LocalDecl:
        case ir::StmtKind::ExprStmt:
            collectExprSlots(s->initOrReturnOrExpr.get(), used);
            return;
        case ir::StmtKind::Asm:
            markAsmReferencedLocals(s->asmText, localSlots, used);
            return;
        case ir::StmtKind::Break:
        case ir::StmtKind::Continue:
        case ir::StmtKind::Empty:
        case ir::StmtKind::Label:
        case ir::StmtKind::Goto:
            return;
    }
}

// A call or embedded assignment (e.g. `x = (y = 5)`) must survive even once
// the variable it initializes turns out to be dead.
bool hasSideEffect(const ir::Expr *e) {
    if (!e) return false;
    switch (e->kind) {
        case ir::ExprKind::Call:
        case ir::ExprKind::Intrinsic:
        case ir::ExprKind::Assign:
        case ir::ExprKind::DerefAssign:
            return true;
        default:
            break;
    }
    if (hasSideEffect(e->lhs.get())) return true;
    if (hasSideEffect(e->rhs.get())) return true;
    for (const auto &arg : e->args) {
        if (hasSideEffect(arg.get())) return true;
    }
    return false;
}

// A switch lowers (IRBuilder.cpp's buildSwitch()) to a flat `L1: B1  L2: B2
// ... Lend:` block dispatched into via `goto`, so a Label anywhere in the
// statements after a `return` is a real jump target, not dead code.
bool containsLabel(const ir::Stmt *s) {
    if (!s) return false;
    switch (s->kind) {
        case ir::StmtKind::Label:
            return true;
        case ir::StmtKind::Block:
            for (const auto &child : s->body) {
                if (containsLabel(child.get())) return true;
            }
            return false;
        case ir::StmtKind::If:
            return containsLabel(s->thenStmt.get()) || containsLabel(s->elseStmt.get());
        case ir::StmtKind::While:
            return containsLabel(s->loopBody.get()) || containsLabel(s->postStmt.get());
        default:
            return false;
    }
}

// Drops statements after the first `return` in a block and bare `;`
// statements, then recurses. Pass 1 of 2; see run()'s comment on ordering.
void removeUnreachable(ir::Stmt *s, bool &changed, const std::string &sourceFile, bool verbose) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block: {
            for (size_t i = 0; i < s->body.size(); i++) {
                if (s->body[i]->kind == ir::StmtKind::Return && i + 1 < s->body.size()) {
                    bool targetedLater = false;
                    for (size_t j = i + 1; j < s->body.size(); j++) {
                        if (containsLabel(s->body[j].get())) {
                            targetedLater = true;
                            break;
                        }
                    }
                    if (targetedLater) break;  // a later statement is a jump target - can't truncate past it
                    if (verbose) {
                        std::cerr << sourceFile << ": dce: line " << s->body[i]->line << ": removed "
                                   << (s->body.size() - i - 1) << " statement(s) after `return`\n";
                    }
                    s->body.resize(i + 1);
                    changed = true;
                    break;
                }
            }
            size_t before = s->body.size();
            s->body.erase(std::remove_if(s->body.begin(), s->body.end(),
                                           [](const ir::StmtPtr &child) { return child->kind == ir::StmtKind::Empty; }),
                            s->body.end());
            if (s->body.size() != before) {
                if (verbose) {
                    std::cerr << sourceFile << ": dce: removed " << (before - s->body.size())
                               << " empty statement(s)\n";
                }
                changed = true;
            }
            for (auto &child : s->body) removeUnreachable(child.get(), changed, sourceFile, verbose);
            return;
        }
        case ir::StmtKind::If:
            removeUnreachable(s->thenStmt.get(), changed, sourceFile, verbose);
            removeUnreachable(s->elseStmt.get(), changed, sourceFile, verbose);
            return;
        case ir::StmtKind::While:
            removeUnreachable(s->loopBody.get(), changed, sourceFile, verbose);
            removeUnreachable(s->postStmt.get(), changed, sourceFile, verbose);
            return;
        default:
            return;
    }
}

// Pass 2: drops (or reduces to a bare expression statement, if its
// initializer has a side effect) every LocalDecl whose slot isn't in
// `used`, computed after pass 1 so a decl used only from removed
// unreachable code is correctly treated as dead.
void removeDeadDecls(ir::Stmt *s, const std::unordered_set<ir::Slot *> &used, bool &changed,
                       const std::string &sourceFile, bool verbose) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block: {
            std::vector<ir::StmtPtr> newBody;
            newBody.reserve(s->body.size());
            for (auto &child : s->body) {
                // A 'volatile' local's own declaration-time initializer (if
                // any) is a real, required store - never dropped just
                // because nothing reads the slot again afterward.
                if (child->kind == ir::StmtKind::LocalDecl && used.find(child->declSlot) == used.end() &&
                    !child->declSlot->isVolatile) {
                    changed = true;
                    bool isArray = child->declSlot->arraySize > 0;
                    if (isArray || !child->initOrReturnOrExpr || !hasSideEffect(child->initOrReturnOrExpr.get())) {
                        if (verbose) {
                            std::cerr << sourceFile << ": dce: line " << child->line << ": removed unused local `"
                                       << child->declSlot->sourceName << "`\n";
                        }
                        continue;  // drop the declaration entirely
                    }
                    if (verbose) {
                        std::cerr << sourceFile << ": dce: line " << child->line << ": local `"
                                   << child->declSlot->sourceName
                                   << "` is unused but its initializer has side effects; kept as an expression "
                                      "statement\n";
                    }
                    child->kind = ir::StmtKind::ExprStmt;
                    child->declSlot = nullptr;
                    newBody.push_back(std::move(child));
                    continue;
                }
                removeDeadDecls(child.get(), used, changed, sourceFile, verbose);
                newBody.push_back(std::move(child));
            }
            s->body = std::move(newBody);
            return;
        }
        case ir::StmtKind::If:
            removeDeadDecls(s->thenStmt.get(), used, changed, sourceFile, verbose);
            removeDeadDecls(s->elseStmt.get(), used, changed, sourceFile, verbose);
            return;
        case ir::StmtKind::While:
            removeDeadDecls(s->loopBody.get(), used, changed, sourceFile, verbose);
            removeDeadDecls(s->postStmt.get(), used, changed, sourceFile, verbose);
            return;
        default:
            return;
    }
}

}  // namespace

bool DeadCodeElimination::run(ir::Program &prog, const std::string &sourceFile, bool verbose) const {
    bool changed = false;
    for (auto &fb : prog.functionBodies) {
        // Pass 1 must settle reachability before pass 2 collects uses, or a
        // local referenced only from soon-to-be-removed code would wrongly
        // survive.
        removeUnreachable(fb.body.get(), changed, sourceFile, verbose);

        std::vector<ir::Slot *> localDecls;
        collectLocalDeclSlots(fb.body.get(), localDecls);

        std::unordered_set<ir::Slot *> used;
        collectStmtSlots(fb.body.get(), localDecls, used);
        removeDeadDecls(fb.body.get(), used, changed, sourceFile, verbose);
    }
    return changed;
}

}  // namespace rcc
