#pragma once

#include <map>
#include <string>
#include <vector>

#include "ast/AST.h"

namespace rcc {

// A source language's path from a file on disk into the shared rcc::AST
// (src/ast/AST.h). Everything past this point - IRBuilder, the
// optimizers, and every target's Codegen - is language-agnostic and
// shared by every Frontend implementation.
class Frontend {
   public:
    virtual ~Frontend() = default;

    // Parses one source file and appends its functions/globals/structs
    // onto `combined`, tagging each with `srcPath` (see FunctionDecl/
    // GlobalVar/StructDecl's own sourceFile field in AST.h).
    // `predefinedMacros` and `includePaths` (main.cpp's `-I<dir>` list)
    // are only meaningful to a Frontend that runs a C-style preprocessor;
    // one that doesn't can ignore both. Throws std::runtime_error on a
    // syntax error.
    virtual void parseAndMergeFile(const std::string &srcPath,
                                    const std::map<std::string, std::string> &predefinedMacros,
                                    const std::vector<std::string> &includePaths, Program &combined) const = 0;
};

}  // namespace rcc
