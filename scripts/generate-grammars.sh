#!/usr/bin/env bash
# Regenerates src/generated/ (checked into git) from grammar/*.g4 with
# the real ANTLR4 tool. rcc's own build (the Makefile) no longer runs
# ANTLR at all - it just compiles whatever's already in src/generated/
# - so the only time this script needs to run is right after editing
# a .g4 file, by hand, as its own separate step: regenerate, review
# the diff under src/generated/, then commit both together.
#
# This also means the real ANTLR4 *tool* (Java + the jar) is a
# contributor-machine-only dependency now, not a build or CI one -
# only the ANTLR4 C++ *runtime* (headers/lib the generated code
# itself calls into) still needs to be available wherever rcc is
# actually built.
#
# Usage:
#   scripts/generate-grammars.sh                 # uses `antlr` on PATH
#   ANTLR="java -jar /path/to/antlr-4.13.2-complete.jar" \
#       scripts/generate-grammars.sh             # or an explicit jar

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

ANTLR="${ANTLR:-antlr}"
GRAMMAR_DIR="$ROOT_DIR/grammar"
GEN_DIR="$ROOT_DIR/src/generated"

rm -rf "$GEN_DIR"
mkdir -p "$GEN_DIR"

# One subdirectory per grammar under grammar/ (c/, rccasm/, rccir/,
# basic/, ...) - every generated file still lands flat in $GEN_DIR
# regardless of which subdirectory its .g4 source came from.
#
# Same per-grammar invocations, and the same lexer-before-parser-in-
# one-invocation reason, as the Makefile's own (now-removed) grammar-
# generation rules used to document: a split lexer/parser pair's
# parser needs its lexer's own .tokens file, which only exists once
# that lexer has been generated - one invocation naming both files
# (lexer first) generates it as a side effect before the parser half
# of the same invocation needs it.
$ANTLR -Dlanguage=Cpp -visitor -no-listener -o "$GEN_DIR" \
    "$GRAMMAR_DIR/c/CLexer.g4" "$GRAMMAR_DIR/c/CParser.g4"

$ANTLR -Dlanguage=Cpp -visitor -no-listener -o "$GEN_DIR" \
    "$GRAMMAR_DIR/rccasm/RccAsm.g4"

$ANTLR -Dlanguage=Cpp -visitor -no-listener -o "$GEN_DIR" \
    "$GRAMMAR_DIR/rccir/RccIRLexer.g4" "$GRAMMAR_DIR/rccir/RccIRParser.g4"

# BasicLexer.g4/BasicParser.g4 (see ../docs/basic-language.md), consumed
# by src/frontend/basic/BasicFrontend.cpp.
$ANTLR -Dlanguage=Cpp -visitor -no-listener -o "$GEN_DIR" \
    "$GRAMMAR_DIR/basic/BasicLexer.g4" "$GRAMMAR_DIR/basic/BasicParser.g4"

# PascalLexer.g4/PascalParser.g4 (see ../docs/pascal-language.md).
# Grammar only for now - no src/frontend/pascal/ consumes this yet.
$ANTLR -Dlanguage=Cpp -visitor -no-listener -o "$GEN_DIR" \
    "$GRAMMAR_DIR/pascal/PascalLexer.g4" "$GRAMMAR_DIR/pascal/PascalParser.g4"

# KLexer.g4/KParser.g4 (see ../docs/k-language.md), consumed by
# src/frontend/k/KFrontend.cpp. Run from inside grammar/k/ itself
# (rather than naming the files with a grammar/k/ prefix, like every
# invocation above does) - ANTLR resolves KParser.g4's tokenVocab
# against the just-generated KLexer.tokens relative to the .g4's own
# directory as given on the command line, which only lines up with
# where it actually lands under $GEN_DIR when that directory is '.'.
(cd "$GRAMMAR_DIR/k" && $ANTLR -Dlanguage=Cpp -visitor -no-listener -o "$GEN_DIR" \
    "KLexer.g4" "KParser.g4")

echo "Regenerated $GEN_DIR - review the diff and commit it along with the .g4 change." >&2
