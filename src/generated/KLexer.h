
// Generated from KLexer.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"




class  KLexer : public antlr4::Lexer {
public:
  enum {
    CLASS_KW = 1, INT8_KW = 2, INT16_KW = 3, INT32_KW = 4, INT64_KW = 5, 
    VOID_KW = 6, IF_KW = 7, ELSE_KW = 8, RETURN_KW = 9, SIZEOF_KW = 10, 
    THIS_KW = 11, LPAREN = 12, RPAREN = 13, LBRACK = 14, RBRACK = 15, LBRACE = 16, 
    RBRACE = 17, SEMI = 18, COMMA = 19, DOT = 20, ASSIGN = 21, STAR = 22, 
    MINUS = 23, BANG = 24, TILDE = 25, SLASH = 26, PERCENT = 27, PLUS = 28, 
    LE = 29, GE = 30, LT = 31, GT = 32, EQ = 33, NE = 34, ANDAND = 35, OROR = 36, 
    PLUSEQ = 37, MINUSEQ = 38, STAREQ = 39, SLASHEQ = 40, PERCENTEQ = 41, 
    INC = 42, DEC = 43, QUESTION = 44, COLON = 45, Identifier = 46, IntLiteral = 47, 
    LineComment = 48, BlockComment = 49, Whitespace = 50, ASM_BEGIN = 51, 
    ASM_TEXT = 52, ASM_END = 53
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

