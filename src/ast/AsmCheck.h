#pragma once

#include <string>

namespace rcc {

// Whether an `asm { ... }` block's text is checked against the shared
// rccasm grammar eagerly, at parse time (the default - see
// setAsmGrammarCheck). main.cpp turns this off for a target whose own
// backend assembler parses its own vendor syntax instead (68000,
// pdp11, VAX, ...) - see Codegen.h's parsesOwnAsmSyntax().
bool asmGrammarCheckEnabled();
void setAsmGrammarCheck(bool enabled);

// Checks `asmText` (the raw text of one `asm { ... }` block, as every
// language frontend's own statement-lowering code already captures it
// verbatim into Stmt::asmText) against the shared rccasm grammar
// (grammar/rccasm/RccAsm.g4), throwing std::runtime_error naming the
// source line of the offending asm line - same grammar, same error
// shape, a backend's own in-process assembler would otherwise only
// report much later, at codegen time. `firstTextLine` is the source
// line holding the block's first character of text (the one right
// after its '{'), so the asm text's own line N is source line
// `firstTextLine + N - 1`. A no-op when asmGrammarCheckEnabled() is
// false.
void checkAsmSyntax(const std::string &asmText, int firstTextLine);

}  // namespace rcc
