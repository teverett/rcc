#include "AsmCheck.h"

#include <sstream>
#include <stdexcept>

#include "ANTLRInputStream.h"
#include "BaseErrorListener.h"
#include "CommonTokenStream.h"
#include "RccAsmLexer.h"
#include "RccAsmParser.h"

namespace rcc {

namespace {

// `asm { ... }` text is copied verbatim and only ever parsed by the backend
// assembler at codegen time; checkAsmSyntax runs the same grammar/parser
// eagerly here so a typo is reported at the asm block's own source line
// instead of surfacing later as an uncaught exception deep in a backend
// assembler.
class AsmSyntaxErrorListener : public antlr4::BaseErrorListener {
   public:
    void syntaxError(antlr4::Recognizer *, antlr4::Token *, size_t line, size_t col, const std::string &msg,
                      std::exception_ptr) override {
        if (firstError.empty()) {
            firstError = msg;
            errorLine = line;
            errorCol = col;
        }
    }
    std::string firstError;
    size_t errorLine = 0;
    size_t errorCol = 0;
};

bool g_asmGrammarCheck = true;

}  // namespace

bool asmGrammarCheckEnabled() { return g_asmGrammarCheck; }
void setAsmGrammarCheck(bool enabled) { g_asmGrammarCheck = enabled; }

void checkAsmSyntax(const std::string &asmText, int firstTextLine) {
    if (!g_asmGrammarCheck) return;

    std::string text = asmText;
    if (!text.empty() && text.back() != '\n') text += "\n";

    antlr4::ANTLRInputStream input(text);
    RccAsmLexer lexer(&input);
    AsmSyntaxErrorListener errors;
    lexer.removeErrorListeners();
    lexer.addErrorListener(&errors);

    antlr4::CommonTokenStream tokens(&lexer);
    RccAsmParser parser(&tokens);
    parser.removeErrorListeners();
    parser.addErrorListener(&errors);

    parser.program();

    if (!errors.firstError.empty()) {
        std::istringstream lines(text);
        std::string lineText;
        for (size_t i = 0; i < errors.errorLine && std::getline(lines, lineText); i++) {
        }
        size_t b = lineText.find_first_not_of(" \t");
        size_t e = lineText.find_last_not_of(" \t\r");
        lineText = b == std::string::npos ? "" : lineText.substr(b, e - b + 1);
        throw std::runtime_error("line " + std::to_string(firstTextLine + static_cast<int>(errors.errorLine) - 1) +
                                 ": asm { ... }: syntax error at column " + std::to_string(errors.errorCol + 1) + ": " +
                                 errors.firstError + " in '" + lineText + "'");
    }
}

}  // namespace rcc
