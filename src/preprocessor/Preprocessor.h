#pragma once

#include <map>
#include <string>
#include <vector>

namespace rcc {

// Runs the text-level preprocessor over `path` and everything it recursively
// `#include`s, before ANTLR sees it. `predefined` seeds the macro table
// (main.cpp passes target macros like __PDP7__/__8086__); each top-level
// file gets a fresh copy, but macros persist across its own include tree.
// `includePaths` is main.cpp's `-I<dir>` list, searched in order (after the
// including file's own directory for a `"..."` include, and before falling
// back to the as-given/cwd-relative path either form already allowed).
std::string preprocess(const std::string &path, const std::map<std::string, std::string> &predefined,
                        const std::vector<std::string> &includePaths = {});

}  // namespace rcc
