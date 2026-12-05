
// Generated from /Users/tom/projects/rcc/grammar/c/CLexer.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"




class  CLexer : public antlr4::Lexer {
public:
  enum {
    INT_KW = 1, CHAR_KW = 2, SHORT_KW = 3, LONG_KW = 4, FLOAT_KW = 5, DOUBLE_KW = 6, 
    SIGNED_KW = 7, UNSIGNED_KW = 8, VOID_KW = 9, SIZEOF_KW = 10, IF_KW = 11, 
    ELSE_KW = 12, WHILE_KW = 13, FOR_KW = 14, SWITCH_KW = 15, CASE_KW = 16, 
    DEFAULT_KW = 17, RETURN_KW = 18, BREAK_KW = 19, CONTINUE_KW = 20, GOTO_KW = 21, 
    EXTERN_KW = 22, STATIC_KW = 23, CONST_KW = 24, REGISTER_KW = 25, VOLATILE_KW = 26, 
    STRUCT_KW = 27, ENUM_KW = 28, LPAREN = 29, RPAREN = 30, LBRACK = 31, 
    RBRACK = 32, LBRACE = 33, RBRACE = 34, AT = 35, SEMI = 36, COMMA = 37, 
    ASSIGN = 38, STAR = 39, AMP = 40, MINUS = 41, BANG = 42, TILDE = 43, 
    SLASH = 44, PERCENT = 45, PLUS = 46, SHL = 47, SHR = 48, LE = 49, GE = 50, 
    LT = 51, GT = 52, EQ = 53, NE = 54, CARET = 55, PIPE = 56, ANDAND = 57, 
    OROR = 58, PLUSEQ = 59, MINUSEQ = 60, STAREQ = 61, SLASHEQ = 62, PERCENTEQ = 63, 
    AMPEQ = 64, CARETEQ = 65, PIPEEQ = 66, SHLEQ = 67, SHREQ = 68, INC = 69, 
    DEC = 70, QUESTION = 71, COLON = 72, DOT = 73, ARROW = 74, IDENT = 75, 
    NUMBER = 76, FLOAT_NUMBER = 77, CHARLIT = 78, STRINGLIT = 79, LINE_COMMENT = 80, 
    BLOCK_COMMENT = 81, WS = 82, ASM_BEGIN = 83, ASM_TEXT = 84, ASM_END = 85
  };

  enum {
    ASM_MODE = 1
  };

  explicit CLexer(antlr4::CharStream *input);

  ~CLexer() override;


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

