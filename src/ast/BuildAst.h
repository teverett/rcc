#pragma once

#include "AST.h"
#include "AsmCheck.h"
#include "CParser.h"

namespace rcc {

// Walks an ANTLR parse tree into the AST.h data model, dispatching on the
// labeled-alternative Context subclasses via dynamic_cast rather than the
// generated Visitor interface. `asm { }` text is checked against the shared
// rccasm grammar as each one is lowered - see AsmCheck.h's setAsmGrammarCheck.
Program buildProgram(CParser::ProgramContext *ctx);

}  // namespace rcc
