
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
    STRUCT_KW = 27, UNION_KW = 28, ENUM_KW = 29, LPAREN = 30, RPAREN = 31, 
    LBRACK = 32, RBRACK = 33, LBRACE = 34, RBRACE = 35, AT = 36, SEMI = 37, 
    COMMA = 38, ASSIGN = 39, STAR = 40, AMP = 41, MINUS = 42, BANG = 43, 
    TILDE = 44, SLASH = 45, PERCENT = 46, PLUS = 47, SHL = 48, SHR = 49, 
    LE = 50, GE = 51, LT = 52, GT = 53, EQ = 54, NE = 55, CARET = 56, PIPE = 57, 
    ANDAND = 58, OROR = 59, PLUSEQ = 60, MINUSEQ = 61, STAREQ = 62, SLASHEQ = 63, 
    PERCENTEQ = 64, AMPEQ = 65, CARETEQ = 66, PIPEEQ = 67, SHLEQ = 68, SHREQ = 69, 
    INC = 70, DEC = 71, QUESTION = 72, COLON = 73, DOT = 74, ARROW = 75, 
    IDENT = 76, NUMBER = 77, FLOAT_NUMBER = 78, CHARLIT = 79, STRINGLIT = 80, 
    LINE_COMMENT = 81, BLOCK_COMMENT = 82, WS = 83, ASM_BEGIN = 84, ASM_TEXT = 85, 
    ASM_END = 86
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

