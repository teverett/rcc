
// Generated from /Users/tom/projects/rcc/grammar/rccir/RccIRLexer.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"




class  RccIRLexer : public antlr4::Lexer {
public:
  enum {
    GLOBALS_HEADER = 1, FUNCTIONS_HEADER = 2, INT_KW = 3, CHAR_KW = 4, SHORT_KW = 5, 
    LONG_KW = 6, FLOAT_KW = 7, DOUBLE_KW = 8, UNSIGNED_KW = 9, VOID_KW = 10, 
    STRUCT_KW = 11, UNION_KW = 12, LOCAL_KW = 13, IF_KW = 14, ELSE_KW = 15, 
    WHILE_KW = 16, RETURN_KW = 17, BREAK_KW = 18, CONTINUE_KW = 19, GOTO_KW = 20, 
    POST_KW = 21, OLDVAL_KW = 22, LPAREN = 23, RPAREN = 24, LBRACK = 25, 
    RBRACK = 26, LBRACE = 27, RBRACE = 28, SEMI = 29, COMMA = 30, ASSIGN = 31, 
    HASH = 32, STAR = 33, AMP = 34, MINUS = 35, BANG = 36, TILDE = 37, SLASH = 38, 
    PERCENT = 39, PLUS = 40, SHL = 41, SHR = 42, LE = 43, GE = 44, LT = 45, 
    GT = 46, EQ = 47, NE = 48, CARET = 49, PIPE = 50, ANDAND = 51, OROR = 52, 
    PLUSEQ = 53, MINUSEQ = 54, STAREQ = 55, SLASHEQ = 56, PERCENTEQ = 57, 
    AMPEQ = 58, CARETEQ = 59, PIPEEQ = 60, SHLEQ = 61, SHREQ = 62, QUESTION = 63, 
    COLON = 64, IDENT = 65, NUMBER = 66, FLOAT_NUMBER = 67, WS = 68, ASM_BEGIN = 69, 
    ASM_TEXT = 70, ASM_END = 71
  };

  enum {
    ASM_MODE = 1
  };

  explicit RccIRLexer(antlr4::CharStream *input);

  ~RccIRLexer() override;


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

