#include "optimizers/unused_global_elimination/UnusedGlobalElimination.h"

#include <algorithm>
#include <memory>
#include <unordered_set>
#include <vector>

namespace rcc {

namespace {

// Only adds a Global Slot to `live` (Local/Param can't be referenced
// outside their own function), queuing each newly-discovered one so its
// own array initializer gets followed too.
void collectLiveGlobals(const ir::Expr *e, std::unordered_set<ir::Slot *> &live, std::vector<ir::Slot *> &worklist) {
    if (!e) return;
    if (e->slot && e->slot->kind == ir::SlotKind::Global && live.insert(e->slot).second) {
        worklist.push_back(e->slot);
    }
    collectLiveGlobals(e->lhs.get(), live, worklist);
    collectLiveGlobals(e->rhs.get(), live, worklist);
    for (const auto &arg : e->args) collectLiveGlobals(arg.get(), live, worklist);
}

// asm{} text is opaque target-specific assembly, not parsed as C - there's no
// precise way to tell "a label referencing this global" from an unrelated
// identifier (a register name, a local label, a mnemonic). A substring check
// against the global's own name errs conservatively: it can only ever keep a
// global alive that asm{} doesn't really touch, never discard one that does,
// since every backend's own global label is built by appending/prefixing
// text onto the C name itself (e.g. "g_" + name), never by replacing it.
void markAsmReferencedGlobals(const std::string &asmText, const std::vector<std::unique_ptr<ir::Slot>> &allSlots,
                               std::unordered_set<ir::Slot *> &live, std::vector<ir::Slot *> &worklist) {
    for (const auto &slot : allSlots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        if (slot->sourceName.empty()) continue;
        if (asmText.find(slot->sourceName) == std::string::npos) continue;
        if (live.insert(slot.get()).second) worklist.push_back(slot.get());
    }
}

void collectLiveGlobals(const ir::Stmt *s, const std::vector<std::unique_ptr<ir::Slot>> &allSlots,
                         std::unordered_set<ir::Slot *> &live, std::vector<ir::Slot *> &worklist) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block:
            for (const auto &child : s->body) collectLiveGlobals(child.get(), allSlots, live, worklist);
            return;
        case ir::StmtKind::If:
            collectLiveGlobals(s->cond.get(), live, worklist);
            collectLiveGlobals(s->thenStmt.get(), allSlots, live, worklist);
            collectLiveGlobals(s->elseStmt.get(), allSlots, live, worklist);
            return;
        case ir::StmtKind::While:
            collectLiveGlobals(s->cond.get(), live, worklist);
            collectLiveGlobals(s->loopBody.get(), allSlots, live, worklist);
            collectLiveGlobals(s->postStmt.get(), allSlots, live, worklist);
            return;
        case ir::StmtKind::LocalDecl:
            for (const auto &elem : s->declSlot->arrayInit) {
                if (elem.isSymbol && elem.slot && elem.slot->kind == ir::SlotKind::Global &&
                    live.insert(elem.slot).second) {
                    worklist.push_back(elem.slot);
                }
            }
            collectLiveGlobals(s->initOrReturnOrExpr.get(), live, worklist);
            return;
        case ir::StmtKind::Return:
        case ir::StmtKind::ExprStmt:
            collectLiveGlobals(s->initOrReturnOrExpr.get(), live, worklist);
            return;
        case ir::StmtKind::Asm:
            markAsmReferencedGlobals(s->asmText, allSlots, live, worklist);
            return;
        case ir::StmtKind::Break:
        case ir::StmtKind::Continue:
        case ir::StmtKind::Empty:
        case ir::StmtKind::Label:
        case ir::StmtKind::Goto:
            return;
    }
}

}  // namespace

bool UnusedGlobalElimination::run(ir::Program &prog, const std::string &, bool) const {
    std::unordered_set<ir::Slot *> live;
    std::vector<ir::Slot *> worklist;

    for (const auto &fb : prog.functionBodies) collectLiveGlobals(fb.body.get(), prog.slots, live, worklist);

    // Fixpoint: a global reached through another global's array
    // initializer is live only once that other global is confirmed live.
    while (!worklist.empty()) {
        ir::Slot *g = worklist.back();
        worklist.pop_back();
        for (const auto &elem : g->arrayInit) {
            if (elem.isSymbol && elem.slot && elem.slot->kind == ir::SlotKind::Global && live.insert(elem.slot).second) {
                worklist.push_back(elem.slot);
            }
        }
    }

    bool changed = false;
    prog.slots.erase(std::remove_if(prog.slots.begin(), prog.slots.end(),
                                      [&](const std::unique_ptr<ir::Slot> &slot) {
                                          if (slot->kind != ir::SlotKind::Global) return false;
                                          if (slot->isExternal || slot->hasAddress) return false;
                                          if (live.count(slot.get())) return false;
                                          changed = true;
                                          return true;
                                      }),
                       prog.slots.end());
    return changed;
}

}  // namespace rcc
