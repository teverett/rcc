#pragma once

#include "frontend/Frontend.h"

namespace rcc {

// The K frontend - see docs/k-language.md for the subset this accepts:
// KLexer.g4/KParser.g4 (ANTLR) -> rcc::AST. K's classes and generics
// have no analog anywhere else in rcc (AST.h only has structs and
// plain functions) - KFrontend.cpp lowers them by monomorphizing every
// distinct instantiation the program actually uses onto its own
// struct (mangled `ClassName_arg1_arg2...`) plus one free function per
// method (mangled `Tag__methodName`, an implicit pointer-to-struct
// `this` param prepended) - see KFrontend.cpp's own header comment.
class KFrontend : public Frontend {
   public:
    void parseAndMergeFile(const std::string &srcPath, const std::map<std::string, std::string> &predefinedMacros,
                            const std::vector<std::string> &includePaths, Program &combined) const override;
};

}  // namespace rcc
