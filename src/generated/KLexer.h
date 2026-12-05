
// Generated from KLexer.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"




class  KLexer : public antlr4::Lexer {
public:
  enum {
    CLASS_KW = 1, INT8_KW = 2, INT16_KW = 3, INT32_KW = 4, INT64_KW = 5, 
    VOID_KW = 6, IF_KW = 7, ELSE_KW = 8, FOREACH_KW = 9, RETURN_KW = 10, 
    SIZEOF_KW = 11, THIS_KW = 12, LPAREN = 13, RPAREN = 14, LBRACK = 15, 
    RBRACK = 16, LBRACE = 17, RBRACE = 18, SEMI = 19, COMMA = 20, DOT = 21, 
    ASSIGN = 22, STAR = 23, MINUS = 24, BANG = 25, TILDE = 26, SLASH = 27, 
    PERCENT = 28, PLUS = 29, LE = 30, GE = 31, LT = 32, GT = 33, EQ = 34, 
    NE = 35, ANDAND = 36, OROR = 37, PLUSEQ = 38, MINUSEQ = 39, STAREQ = 40, 
    SLASHEQ = 41, PERCENTEQ = 42, INC = 43, DEC = 44, QUESTION = 45, COLON = 46, 
    Identifier = 47, IntLiteral = 48, LineComment = 49, BlockComment = 50, 
    Whitespace = 51, ASM_BEGIN = 52, ASM_TEXT = 53, ASM_END = 54
  };

  enum {
    ASM_MODE = 1
  };

  explicit KLexer(antlr4::CharStream *input);

  ~KLexer() override;


  std::string getGrammarFileName() const override;

  const std::vector<std::string>& getRuleNames() const override;

  const std::vector<std::string>& getChannelNames() const override;

  const std::vector<std::string>& getModeNames() const override;

  const antlr4::dfa::Vocabulary& getVocabulary() const override;

  antlr4::atn::SerializedATNView getSerializedATN() const override;

  const antlr4::atn::ATN& getATN() const override;

  // By default the static state used to implement the lexer is lazily initialized during the first
  // call to the constructor. You can call this function if you wish to initialize the static state
  // ahead of time.
  static void initialize();

private:

  // Individual action functions triggered by action() above.

  // Individual semantic predicate functions triggered by sempred() above.

};

