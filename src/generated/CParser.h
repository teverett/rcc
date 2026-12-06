
// Generated from /Users/tom/projects/rcc/grammar/c/CParser.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"




class  CParser : public antlr4::Parser {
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
    RuleProgram = 0, RuleTypeSpec = 1, RuleBaseTypeSpec = 2, RuleTopLevelDecl = 3, 
    RuleStructDecl = 4, RuleUnionDecl = 5, RuleStructMember = 6, RuleFuncPtrParamTypeList = 7, 
    RuleEnumDecl = 8, RuleEnumMember = 9, RuleFunctionDecl = 10, RuleReturnTypeSpec = 11, 
    RuleParamList = 12, RuleParam = 13, RuleGlobalDecl = 14, RuleExternDeclarator = 15, 
    RuleGlobalDeclarator = 16, RuleArrayInit = 17, RuleArrayInitElem = 18, 
    RuleBlock = 19, RuleStatement = 20, RuleSimpleStmt = 21, RuleLocalDeclarator = 22, 
    RuleStaticLocalDeclarator = 23, RuleSwitchCase = 24, RuleAssignOp = 25, 
    RuleExpr = 26, RuleCondExpr = 27, RuleArgList = 28
  };

  explicit CParser(antlr4::TokenStream *input);

  CParser(antlr4::TokenStream *input, const antlr4::atn::ParserATNSimulatorOptions &options);

  ~CParser() override;

  std::string getGrammarFileName() const override;

  const antlr4::atn::ATN& getATN() const override;

  const std::vector<std::string>& getRuleNames() const override;

  const antlr4::dfa::Vocabulary& getVocabulary() const override;

  antlr4::atn::SerializedATNView getSerializedATN() const override;


  class ProgramContext;
  class TypeSpecContext;
  class BaseTypeSpecContext;
  class TopLevelDeclContext;
  class StructDeclContext;
  class UnionDeclContext;
  class StructMemberContext;
  class FuncPtrParamTypeListContext;
  class EnumDeclContext;
  class EnumMemberContext;
  class FunctionDeclContext;
  class ReturnTypeSpecContext;
  class ParamListContext;
  class ParamContext;
  class GlobalDeclContext;
  class ExternDeclaratorContext;
  class GlobalDeclaratorContext;
  class ArrayInitContext;
  class ArrayInitElemContext;
  class BlockContext;
  class StatementContext;
  class SimpleStmtContext;
  class LocalDeclaratorContext;
  class StaticLocalDeclaratorContext;
  class SwitchCaseContext;
  class AssignOpContext;
  class ExprContext;
  class CondExprContext;
  class ArgListContext; 

  class  ProgramContext : public antlr4::ParserRuleContext {
  public:
    ProgramContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *EOF();
    std::vector<TopLevelDeclContext *> topLevelDecl();
    TopLevelDeclContext* topLevelDecl(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ProgramContext* program();

  class  TypeSpecContext : public antlr4::ParserRuleContext {
  public:
    TypeSpecContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    BaseTypeSpecContext *baseTypeSpec();
    std::vector<antlr4::tree::TerminalNode *> STAR();
    antlr4::tree::TerminalNode* STAR(size_t i);
    antlr4::tree::TerminalNode *VOID_KW();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  TypeSpecContext* typeSpec();

  class  BaseTypeSpecContext : public antlr4::ParserRuleContext {
  public:
    BaseTypeSpecContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    BaseTypeSpecContext() = default;
    void copyFrom(BaseTypeSpecContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  CharTypeContext : public BaseTypeSpecContext {
  public:
    CharTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *CHAR_KW();
    antlr4::tree::TerminalNode *SIGNED_KW();
    antlr4::tree::TerminalNode *UNSIGNED_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  DoubleTypeContext : public BaseTypeSpecContext {
  public:
    DoubleTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *DOUBLE_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  FloatTypeContext : public BaseTypeSpecContext {
  public:
    FloatTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *FLOAT_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  SignedOrUnsignedTypeContext : public BaseTypeSpecContext {
  public:
    SignedOrUnsignedTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *SIGNED_KW();
    antlr4::tree::TerminalNode *UNSIGNED_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  StructTypeContext : public BaseTypeSpecContext {
  public:
    StructTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *STRUCT_KW();
    antlr4::tree::TerminalNode *IDENT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  IntTypeContext : public BaseTypeSpecContext {
  public:
    IntTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *INT_KW();
    antlr4::tree::TerminalNode *SIGNED_KW();
    antlr4::tree::TerminalNode *UNSIGNED_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ShortTypeContext : public BaseTypeSpecContext {
  public:
    ShortTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *SHORT_KW();
    antlr4::tree::TerminalNode *INT_KW();
    antlr4::tree::TerminalNode *SIGNED_KW();
    antlr4::tree::TerminalNode *UNSIGNED_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  EnumTypeContext : public BaseTypeSpecContext {
  public:
    EnumTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *ENUM_KW();
    antlr4::tree::TerminalNode *IDENT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  LongLongTypeContext : public BaseTypeSpecContext {
  public:
    LongLongTypeContext(BaseTypeSpecContext *ctx);

    std::vector<antlr4::tree::TerminalNode *> LONG_KW();
    antlr4::tree::TerminalNode* LONG_KW(size_t i);
    antlr4::tree::TerminalNode *INT_KW();
    antlr4::tree::TerminalNode *SIGNED_KW();
    antlr4::tree::TerminalNode *UNSIGNED_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  LongTypeContext : public BaseTypeSpecContext {
  public:
    LongTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *LONG_KW();
    antlr4::tree::TerminalNode *INT_KW();
    antlr4::tree::TerminalNode *SIGNED_KW();
    antlr4::tree::TerminalNode *UNSIGNED_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  UnionTypeContext : public BaseTypeSpecContext {
  public:
    UnionTypeContext(BaseTypeSpecContext *ctx);

    antlr4::tree::TerminalNode *UNION_KW();
    antlr4::tree::TerminalNode *IDENT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  BaseTypeSpecContext* baseTypeSpec();

  class  TopLevelDeclContext : public antlr4::ParserRuleContext {
  public:
    TopLevelDeclContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    FunctionDeclContext *functionDecl();
    GlobalDeclContext *globalDecl();
    StructDeclContext *structDecl();
    UnionDeclContext *unionDecl();
    EnumDeclContext *enumDecl();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  TopLevelDeclContext* topLevelDecl();

  class  StructDeclContext : public antlr4::ParserRuleContext {
  public:
    antlr4::Token *packedTag = nullptr;
    StructDeclContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *STRUCT_KW();
    std::vector<antlr4::tree::TerminalNode *> IDENT();
    antlr4::tree::TerminalNode* IDENT(size_t i);
    antlr4::tree::TerminalNode *LBRACE();
    antlr4::tree::TerminalNode *RBRACE();
    antlr4::tree::TerminalNode *SEMI();
    antlr4::tree::TerminalNode *AT();
    std::vector<StructMemberContext *> structMember();
    StructMemberContext* structMember(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StructDeclContext* structDecl();

  class  UnionDeclContext : public antlr4::ParserRuleContext {
  public:
    antlr4::Token *packedTag = nullptr;
    UnionDeclContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *UNION_KW();
    std::vector<antlr4::tree::TerminalNode *> IDENT();
    antlr4::tree::TerminalNode* IDENT(size_t i);
    antlr4::tree::TerminalNode *LBRACE();
    antlr4::tree::TerminalNode *RBRACE();
    antlr4::tree::TerminalNode *SEMI();
    antlr4::tree::TerminalNode *AT();
    std::vector<StructMemberContext *> structMember();
    StructMemberContext* structMember(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  UnionDeclContext* unionDecl();

  class  StructMemberContext : public antlr4::ParserRuleContext {
  public:
    antlr4::Token *size = nullptr;
    StructMemberContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    TypeSpecContext *typeSpec();
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *SEMI();
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();
    antlr4::tree::TerminalNode *NUMBER();
    ReturnTypeSpecContext *returnTypeSpec();
    std::vector<antlr4::tree::TerminalNode *> LPAREN();
    antlr4::tree::TerminalNode* LPAREN(size_t i);
    antlr4::tree::TerminalNode *STAR();
    std::vector<antlr4::tree::TerminalNode *> RPAREN();
    antlr4::tree::TerminalNode* RPAREN(size_t i);
    FuncPtrParamTypeListContext *funcPtrParamTypeList();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  StructMemberContext* structMember();

  class  FuncPtrParamTypeListContext : public antlr4::ParserRuleContext {
  public:
    FuncPtrParamTypeListContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<TypeSpecContext *> typeSpec();
    TypeSpecContext* typeSpec(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);
    antlr4::tree::TerminalNode *VOID_KW();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  FuncPtrParamTypeListContext* funcPtrParamTypeList();

  class  EnumDeclContext : public antlr4::ParserRuleContext {
  public:
    EnumDeclContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *ENUM_KW();
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *LBRACE();
    std::vector<EnumMemberContext *> enumMember();
    EnumMemberContext* enumMember(size_t i);
    antlr4::tree::TerminalNode *RBRACE();
    antlr4::tree::TerminalNode *SEMI();
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  EnumDeclContext* enumDecl();

  class  EnumMemberContext : public antlr4::ParserRuleContext {
  public:
    antlr4::Token *sign = nullptr;
    antlr4::Token *val = nullptr;
    EnumMemberContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *ASSIGN();
    antlr4::tree::TerminalNode *NUMBER();
    antlr4::tree::TerminalNode *MINUS();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  EnumMemberContext* enumMember();

  class  FunctionDeclContext : public antlr4::ParserRuleContext {
  public:
    FunctionDeclContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    FunctionDeclContext() = default;
    void copyFrom(FunctionDeclContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  ExternFunctionDeclContext : public FunctionDeclContext {
  public:
    ExternFunctionDeclContext(FunctionDeclContext *ctx);

    antlr4::Token *cst = nullptr;
    antlr4::Token *tag = nullptr;
    antlr4::tree::TerminalNode *EXTERN_KW();
    ReturnTypeSpecContext *returnTypeSpec();
    std::vector<antlr4::tree::TerminalNode *> IDENT();
    antlr4::tree::TerminalNode* IDENT(size_t i);
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    antlr4::tree::TerminalNode *SEMI();
    ParamListContext *paramList();
    antlr4::tree::TerminalNode *AT();
    antlr4::tree::TerminalNode *CONST_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  LocalFunctionDeclContext : public FunctionDeclContext {
  public:
    LocalFunctionDeclContext(FunctionDeclContext *ctx);

    antlr4::Token *stat = nullptr;
    antlr4::Token *cst = nullptr;
    antlr4::Token *tag = nullptr;
    antlr4::Token *addr = nullptr;
    ReturnTypeSpecContext *returnTypeSpec();
    std::vector<antlr4::tree::TerminalNode *> IDENT();
    antlr4::tree::TerminalNode* IDENT(size_t i);
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    BlockContext *block();
    antlr4::tree::TerminalNode *SEMI();
    ParamListContext *paramList();
    std::vector<antlr4::tree::TerminalNode *> AT();
    antlr4::tree::TerminalNode* AT(size_t i);
    antlr4::tree::TerminalNode *STATIC_KW();
    antlr4::tree::TerminalNode *CONST_KW();
    antlr4::tree::TerminalNode *NUMBER();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  FunctionDeclContext* functionDecl();

  class  ReturnTypeSpecContext : public antlr4::ParserRuleContext {
  public:
    ReturnTypeSpecContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    TypeSpecContext *typeSpec();
    antlr4::tree::TerminalNode *VOID_KW();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ReturnTypeSpecContext* returnTypeSpec();

  class  ParamListContext : public antlr4::ParserRuleContext {
  public:
    ParamListContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ParamContext *> param();
    ParamContext* param(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);
    antlr4::tree::TerminalNode *VOID_KW();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ParamListContext* paramList();

  class  ParamContext : public antlr4::ParserRuleContext {
  public:
    antlr4::Token *reg = nullptr;
    antlr4::Token *cst = nullptr;
    antlr4::Token *vol = nullptr;
    ParamContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    TypeSpecContext *typeSpec();
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *REGISTER_KW();
    antlr4::tree::TerminalNode *CONST_KW();
    antlr4::tree::TerminalNode *VOLATILE_KW();
    ReturnTypeSpecContext *returnTypeSpec();
    std::vector<antlr4::tree::TerminalNode *> LPAREN();
    antlr4::tree::TerminalNode* LPAREN(size_t i);
    antlr4::tree::TerminalNode *STAR();
    std::vector<antlr4::tree::TerminalNode *> RPAREN();
    antlr4::tree::TerminalNode* RPAREN(size_t i);
    FuncPtrParamTypeListContext *funcPtrParamTypeList();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ParamContext* param();

  class  GlobalDeclContext : public antlr4::ParserRuleContext {
  public:
    GlobalDeclContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    GlobalDeclContext() = default;
    void copyFrom(GlobalDeclContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  GlobalDeclGroupContext : public GlobalDeclContext {
  public:
    GlobalDeclGroupContext(GlobalDeclContext *ctx);

    antlr4::Token *stat = nullptr;
    antlr4::Token *cst = nullptr;
    antlr4::Token *vol = nullptr;
    CParser::GlobalDeclaratorContext *globalDeclaratorContext = nullptr;
    std::vector<GlobalDeclaratorContext *> decl;
    TypeSpecContext *typeSpec();
    antlr4::tree::TerminalNode *SEMI();
    std::vector<GlobalDeclaratorContext *> globalDeclarator();
    GlobalDeclaratorContext* globalDeclarator(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);
    antlr4::tree::TerminalNode *STATIC_KW();
    antlr4::tree::TerminalNode *CONST_KW();
    antlr4::tree::TerminalNode *VOLATILE_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExternDeclGroupContext : public GlobalDeclContext {
  public:
    ExternDeclGroupContext(GlobalDeclContext *ctx);

    antlr4::Token *cst = nullptr;
    antlr4::Token *vol = nullptr;
    CParser::ExternDeclaratorContext *externDeclaratorContext = nullptr;
    std::vector<ExternDeclaratorContext *> decl;
    antlr4::tree::TerminalNode *EXTERN_KW();
    TypeSpecContext *typeSpec();
    antlr4::tree::TerminalNode *SEMI();
    std::vector<ExternDeclaratorContext *> externDeclarator();
    ExternDeclaratorContext* externDeclarator(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);
    antlr4::tree::TerminalNode *CONST_KW();
    antlr4::tree::TerminalNode *VOLATILE_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  GlobalDeclContext* globalDecl();

  class  ExternDeclaratorContext : public antlr4::ParserRuleContext {
  public:
    ExternDeclaratorContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    ExternDeclaratorContext() = default;
    void copyFrom(ExternDeclaratorContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  ExternScalarDeclaratorContext : public ExternDeclaratorContext {
  public:
    ExternScalarDeclaratorContext(ExternDeclaratorContext *ctx);

    antlr4::tree::TerminalNode *IDENT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExternArrayDeclaratorContext : public ExternDeclaratorContext {
  public:
    ExternArrayDeclaratorContext(ExternDeclaratorContext *ctx);

    antlr4::Token *numberToken = nullptr;
    std::vector<antlr4::Token *> dims;
    antlr4::tree::TerminalNode *IDENT();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> NUMBER();
    antlr4::tree::TerminalNode* NUMBER(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  ExternDeclaratorContext* externDeclarator();

  class  GlobalDeclaratorContext : public antlr4::ParserRuleContext {
  public:
    GlobalDeclaratorContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    GlobalDeclaratorContext() = default;
    void copyFrom(GlobalDeclaratorContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  GlobalScalarDeclaratorContext : public GlobalDeclaratorContext {
  public:
    GlobalScalarDeclaratorContext(GlobalDeclaratorContext *ctx);

    antlr4::Token *sign = nullptr;
    antlr4::Token *val = nullptr;
    antlr4::Token *identVal = nullptr;
    antlr4::Token *addr = nullptr;
    std::vector<antlr4::tree::TerminalNode *> IDENT();
    antlr4::tree::TerminalNode* IDENT(size_t i);
    antlr4::tree::TerminalNode *ASSIGN();
    antlr4::tree::TerminalNode *AT();
    std::vector<antlr4::tree::TerminalNode *> NUMBER();
    antlr4::tree::TerminalNode* NUMBER(size_t i);
    antlr4::tree::TerminalNode *FLOAT_NUMBER();
    antlr4::tree::TerminalNode *MINUS();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  GlobalArrayDeclaratorContext : public GlobalDeclaratorContext {
  public:
    GlobalArrayDeclaratorContext(GlobalDeclaratorContext *ctx);

    antlr4::Token *numberToken = nullptr;
    std::vector<antlr4::Token *> dims;
    antlr4::Token *addr = nullptr;
    antlr4::tree::TerminalNode *IDENT();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);
    antlr4::tree::TerminalNode *ASSIGN();
    ArrayInitContext *arrayInit();
    antlr4::tree::TerminalNode *AT();
    std::vector<antlr4::tree::TerminalNode *> NUMBER();
    antlr4::tree::TerminalNode* NUMBER(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  GlobalDeclaratorContext* globalDeclarator();

  class  ArrayInitContext : public antlr4::ParserRuleContext {
  public:
    CParser::ArrayInitElemContext *arrayInitElemContext = nullptr;
    std::vector<ArrayInitElemContext *> elem;
    ArrayInitContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *LBRACE();
    antlr4::tree::TerminalNode *RBRACE();
    std::vector<ArrayInitElemContext *> arrayInitElem();
    ArrayInitElemContext* arrayInitElem(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArrayInitContext* arrayInit();

  class  ArrayInitElemContext : public antlr4::ParserRuleContext {
  public:
    ArrayInitElemContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    ArrayInitElemContext() = default;
    void copyFrom(ArrayInitElemContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  SymArrayElemContext : public ArrayInitElemContext {
  public:
    SymArrayElemContext(ArrayInitElemContext *ctx);

    antlr4::tree::TerminalNode *IDENT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  NumArrayElemContext : public ArrayInitElemContext {
  public:
    NumArrayElemContext(ArrayInitElemContext *ctx);

    antlr4::Token *sign = nullptr;
    antlr4::tree::TerminalNode *NUMBER();
    antlr4::tree::TerminalNode *FLOAT_NUMBER();
    antlr4::tree::TerminalNode *MINUS();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  ArrayInitElemContext* arrayInitElem();

  class  BlockContext : public antlr4::ParserRuleContext {
  public:
    BlockContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *LBRACE();
    antlr4::tree::TerminalNode *RBRACE();
    std::vector<StatementContext *> statement();
    StatementContext* statement(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  BlockContext* block();

  class  StatementContext : public antlr4::ParserRuleContext {
  public:
    StatementContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    StatementContext() = default;
    void copyFrom(StatementContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  ForStmtContext : public StatementContext {
  public:
    ForStmtContext(StatementContext *ctx);

    CParser::SimpleStmtContext *init = nullptr;
    CParser::ExprContext *cond = nullptr;
    CParser::SimpleStmtContext *post = nullptr;
    antlr4::tree::TerminalNode *FOR_KW();
    antlr4::tree::TerminalNode *LPAREN();
    std::vector<antlr4::tree::TerminalNode *> SEMI();
    antlr4::tree::TerminalNode* SEMI(size_t i);
    antlr4::tree::TerminalNode *RPAREN();
    StatementContext *statement();
    std::vector<SimpleStmtContext *> simpleStmt();
    SimpleStmtContext* simpleStmt(size_t i);
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AsmStmtContext : public StatementContext {
  public:
    AsmStmtContext(StatementContext *ctx);

    antlr4::Token *text = nullptr;
    antlr4::tree::TerminalNode *ASM_BEGIN();
    antlr4::tree::TerminalNode *ASM_END();
    antlr4::tree::TerminalNode *ASM_TEXT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  WhileStmtContext : public StatementContext {
  public:
    WhileStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *WHILE_KW();
    antlr4::tree::TerminalNode *LPAREN();
    ExprContext *expr();
    antlr4::tree::TerminalNode *RPAREN();
    StatementContext *statement();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  SimpleStmtWrapperContext : public StatementContext {
  public:
    SimpleStmtWrapperContext(StatementContext *ctx);

    SimpleStmtContext *simpleStmt();
    antlr4::tree::TerminalNode *SEMI();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  GotoStmtContext : public StatementContext {
  public:
    GotoStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *GOTO_KW();
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *SEMI();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  EmptyStmtContext : public StatementContext {
  public:
    EmptyStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *SEMI();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ReturnStmtContext : public StatementContext {
  public:
    ReturnStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *RETURN_KW();
    antlr4::tree::TerminalNode *SEMI();
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  SwitchStmtContext : public StatementContext {
  public:
    SwitchStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *SWITCH_KW();
    antlr4::tree::TerminalNode *LPAREN();
    ExprContext *expr();
    antlr4::tree::TerminalNode *RPAREN();
    antlr4::tree::TerminalNode *LBRACE();
    antlr4::tree::TerminalNode *RBRACE();
    std::vector<SwitchCaseContext *> switchCase();
    SwitchCaseContext* switchCase(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  IfStmtContext : public StatementContext {
  public:
    IfStmtContext(StatementContext *ctx);

    CParser::StatementContext *thenS = nullptr;
    CParser::StatementContext *elseS = nullptr;
    antlr4::tree::TerminalNode *IF_KW();
    antlr4::tree::TerminalNode *LPAREN();
    ExprContext *expr();
    antlr4::tree::TerminalNode *RPAREN();
    std::vector<StatementContext *> statement();
    StatementContext* statement(size_t i);
    antlr4::tree::TerminalNode *ELSE_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  BlockStmtContext : public StatementContext {
  public:
    BlockStmtContext(StatementContext *ctx);

    BlockContext *block();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  BreakStmtContext : public StatementContext {
  public:
    BreakStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *BREAK_KW();
    antlr4::tree::TerminalNode *SEMI();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  LabelStmtContext : public StatementContext {
  public:
    LabelStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *COLON();
    StatementContext *statement();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ContinueStmtContext : public StatementContext {
  public:
    ContinueStmtContext(StatementContext *ctx);

    antlr4::tree::TerminalNode *CONTINUE_KW();
    antlr4::tree::TerminalNode *SEMI();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  StatementContext* statement();

  class  SimpleStmtContext : public antlr4::ParserRuleContext {
  public:
    SimpleStmtContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    SimpleStmtContext() = default;
    void copyFrom(SimpleStmtContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  StaticLocalDeclGroupContext : public SimpleStmtContext {
  public:
    StaticLocalDeclGroupContext(SimpleStmtContext *ctx);

    antlr4::Token *cst = nullptr;
    antlr4::Token *vol = nullptr;
    CParser::StaticLocalDeclaratorContext *staticLocalDeclaratorContext = nullptr;
    std::vector<StaticLocalDeclaratorContext *> decl;
    antlr4::tree::TerminalNode *STATIC_KW();
    TypeSpecContext *typeSpec();
    std::vector<StaticLocalDeclaratorContext *> staticLocalDeclarator();
    StaticLocalDeclaratorContext* staticLocalDeclarator(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);
    antlr4::tree::TerminalNode *CONST_KW();
    antlr4::tree::TerminalNode *VOLATILE_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprStmtContext : public SimpleStmtContext {
  public:
    ExprStmtContext(SimpleStmtContext *ctx);

    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  LocalDeclGroupContext : public SimpleStmtContext {
  public:
    LocalDeclGroupContext(SimpleStmtContext *ctx);

    antlr4::Token *reg = nullptr;
    antlr4::Token *cst = nullptr;
    antlr4::Token *vol = nullptr;
    CParser::LocalDeclaratorContext *localDeclaratorContext = nullptr;
    std::vector<LocalDeclaratorContext *> decl;
    TypeSpecContext *typeSpec();
    std::vector<LocalDeclaratorContext *> localDeclarator();
    LocalDeclaratorContext* localDeclarator(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);
    antlr4::tree::TerminalNode *REGISTER_KW();
    antlr4::tree::TerminalNode *CONST_KW();
    antlr4::tree::TerminalNode *VOLATILE_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  FuncPtrLocalDeclStmtContext : public SimpleStmtContext {
  public:
    FuncPtrLocalDeclStmtContext(SimpleStmtContext *ctx);

    antlr4::Token *reg = nullptr;
    antlr4::Token *cst = nullptr;
    antlr4::Token *vol = nullptr;
    ReturnTypeSpecContext *returnTypeSpec();
    std::vector<antlr4::tree::TerminalNode *> LPAREN();
    antlr4::tree::TerminalNode* LPAREN(size_t i);
    antlr4::tree::TerminalNode *STAR();
    antlr4::tree::TerminalNode *IDENT();
    std::vector<antlr4::tree::TerminalNode *> RPAREN();
    antlr4::tree::TerminalNode* RPAREN(size_t i);
    FuncPtrParamTypeListContext *funcPtrParamTypeList();
    antlr4::tree::TerminalNode *ASSIGN();
    ExprContext *expr();
    antlr4::tree::TerminalNode *REGISTER_KW();
    antlr4::tree::TerminalNode *CONST_KW();
    antlr4::tree::TerminalNode *VOLATILE_KW();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  SimpleStmtContext* simpleStmt();

  class  LocalDeclaratorContext : public antlr4::ParserRuleContext {
  public:
    LocalDeclaratorContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    LocalDeclaratorContext() = default;
    void copyFrom(LocalDeclaratorContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  LocalArrayDeclaratorContext : public LocalDeclaratorContext {
  public:
    LocalArrayDeclaratorContext(LocalDeclaratorContext *ctx);

    antlr4::Token *numberToken = nullptr;
    std::vector<antlr4::Token *> dims;
    antlr4::tree::TerminalNode *IDENT();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);
    antlr4::tree::TerminalNode *ASSIGN();
    ArrayInitContext *arrayInit();
    std::vector<antlr4::tree::TerminalNode *> NUMBER();
    antlr4::tree::TerminalNode* NUMBER(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  LocalScalarDeclaratorContext : public LocalDeclaratorContext {
  public:
    LocalScalarDeclaratorContext(LocalDeclaratorContext *ctx);

    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *ASSIGN();
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  LocalDeclaratorContext* localDeclarator();

  class  StaticLocalDeclaratorContext : public antlr4::ParserRuleContext {
  public:
    StaticLocalDeclaratorContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    StaticLocalDeclaratorContext() = default;
    void copyFrom(StaticLocalDeclaratorContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  StaticLocalArrayDeclaratorContext : public StaticLocalDeclaratorContext {
  public:
    StaticLocalArrayDeclaratorContext(StaticLocalDeclaratorContext *ctx);

    antlr4::Token *numberToken = nullptr;
    std::vector<antlr4::Token *> dims;
    antlr4::tree::TerminalNode *IDENT();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);
    antlr4::tree::TerminalNode *ASSIGN();
    ArrayInitContext *arrayInit();
    std::vector<antlr4::tree::TerminalNode *> NUMBER();
    antlr4::tree::TerminalNode* NUMBER(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  StaticLocalScalarDeclaratorContext : public StaticLocalDeclaratorContext {
  public:
    StaticLocalScalarDeclaratorContext(StaticLocalDeclaratorContext *ctx);

    antlr4::Token *sign = nullptr;
    antlr4::Token *val = nullptr;
    antlr4::Token *identVal = nullptr;
    std::vector<antlr4::tree::TerminalNode *> IDENT();
    antlr4::tree::TerminalNode* IDENT(size_t i);
    antlr4::tree::TerminalNode *ASSIGN();
    antlr4::tree::TerminalNode *NUMBER();
    antlr4::tree::TerminalNode *MINUS();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  StaticLocalDeclaratorContext* staticLocalDeclarator();

  class  SwitchCaseContext : public antlr4::ParserRuleContext {
  public:
    SwitchCaseContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    SwitchCaseContext() = default;
    void copyFrom(SwitchCaseContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  DefaultLabelContext : public SwitchCaseContext {
  public:
    DefaultLabelContext(SwitchCaseContext *ctx);

    antlr4::tree::TerminalNode *DEFAULT_KW();
    antlr4::tree::TerminalNode *COLON();
    std::vector<StatementContext *> statement();
    StatementContext* statement(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  CaseLabelContext : public SwitchCaseContext {
  public:
    CaseLabelContext(SwitchCaseContext *ctx);

    antlr4::Token *sign = nullptr;
    antlr4::Token *val = nullptr;
    antlr4::Token *identVal = nullptr;
    antlr4::tree::TerminalNode *CASE_KW();
    antlr4::tree::TerminalNode *COLON();
    antlr4::tree::TerminalNode *NUMBER();
    antlr4::tree::TerminalNode *IDENT();
    std::vector<StatementContext *> statement();
    StatementContext* statement(size_t i);
    antlr4::tree::TerminalNode *MINUS();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  SwitchCaseContext* switchCase();

  class  AssignOpContext : public antlr4::ParserRuleContext {
  public:
    AssignOpContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode *ASSIGN();
    antlr4::tree::TerminalNode *PLUSEQ();
    antlr4::tree::TerminalNode *MINUSEQ();
    antlr4::tree::TerminalNode *STAREQ();
    antlr4::tree::TerminalNode *SLASHEQ();
    antlr4::tree::TerminalNode *PERCENTEQ();
    antlr4::tree::TerminalNode *AMPEQ();
    antlr4::tree::TerminalNode *CARETEQ();
    antlr4::tree::TerminalNode *PIPEEQ();
    antlr4::tree::TerminalNode *SHLEQ();
    antlr4::tree::TerminalNode *SHREQ();


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  AssignOpContext* assignOp();

  class  ExprContext : public antlr4::ParserRuleContext {
  public:
    ExprContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    ExprContext() = default;
    void copyFrom(ExprContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  AssignMemberExprContext : public ExprContext {
  public:
    AssignMemberExprContext(ExprContext *ctx);

    CParser::CondExprContext *base = nullptr;
    antlr4::Token *name = nullptr;
    CParser::ExprContext *idx = nullptr;
    CParser::AssignOpContext *op = nullptr;
    CParser::ExprContext *val = nullptr;
    antlr4::tree::TerminalNode *DOT();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *IDENT();
    AssignOpContext *assignOp();
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ExprCondContext : public ExprContext {
  public:
    ExprCondContext(ExprContext *ctx);

    CondExprContext *condExpr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AssignIndexExprContext : public ExprContext {
  public:
    AssignIndexExprContext(ExprContext *ctx);

    CParser::ExprContext *exprContext = nullptr;
    std::vector<ExprContext *> idx;
    CParser::AssignOpContext *op = nullptr;
    CParser::ExprContext *val = nullptr;
    antlr4::tree::TerminalNode *IDENT();
    AssignOpContext *assignOp();
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AssignMemberPtrExprContext : public ExprContext {
  public:
    AssignMemberPtrExprContext(ExprContext *ctx);

    CParser::CondExprContext *base = nullptr;
    antlr4::Token *name = nullptr;
    CParser::ExprContext *idx = nullptr;
    CParser::AssignOpContext *op = nullptr;
    CParser::ExprContext *val = nullptr;
    antlr4::tree::TerminalNode *ARROW();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *IDENT();
    AssignOpContext *assignOp();
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AssignParenDerefExprContext : public ExprContext {
  public:
    AssignParenDerefExprContext(ExprContext *ctx);

    CParser::CondExprContext *ptr = nullptr;
    CParser::AssignOpContext *op = nullptr;
    CParser::ExprContext *val = nullptr;
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *STAR();
    antlr4::tree::TerminalNode *RPAREN();
    CondExprContext *condExpr();
    AssignOpContext *assignOp();
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AssignIndexPtrExprContext : public ExprContext {
  public:
    AssignIndexPtrExprContext(ExprContext *ctx);

    CParser::ExprContext *ptr = nullptr;
    CParser::ExprContext *exprContext = nullptr;
    std::vector<ExprContext *> idx;
    CParser::AssignOpContext *op = nullptr;
    CParser::ExprContext *val = nullptr;
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);
    AssignOpContext *assignOp();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AssignDerefExprContext : public ExprContext {
  public:
    AssignDerefExprContext(ExprContext *ctx);

    CParser::CondExprContext *ptr = nullptr;
    CParser::AssignOpContext *op = nullptr;
    CParser::ExprContext *val = nullptr;
    antlr4::tree::TerminalNode *STAR();
    CondExprContext *condExpr();
    AssignOpContext *assignOp();
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AssignExprContext : public ExprContext {
  public:
    AssignExprContext(ExprContext *ctx);

    CParser::AssignOpContext *op = nullptr;
    CParser::ExprContext *val = nullptr;
    antlr4::tree::TerminalNode *IDENT();
    AssignOpContext *assignOp();
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  ExprContext* expr();

  class  CondExprContext : public antlr4::ParserRuleContext {
  public:
    CondExprContext(antlr4::ParserRuleContext *parent, size_t invokingState);
   
    CondExprContext() = default;
    void copyFrom(CondExprContext *context);
    using antlr4::ParserRuleContext::copyFrom;

    virtual size_t getRuleIndex() const override;

   
  };

  class  SizeofExprExprContext : public CondExprContext {
  public:
    SizeofExprExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *SIZEOF_KW();
    antlr4::tree::TerminalNode *LPAREN();
    ExprContext *expr();
    antlr4::tree::TerminalNode *RPAREN();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  PreIncDecDerefExprContext : public CondExprContext {
  public:
    PreIncDecDerefExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    CParser::CondExprContext *ptr = nullptr;
    antlr4::tree::TerminalNode *STAR();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *INC();
    antlr4::tree::TerminalNode *DEC();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  CastExprContext : public CondExprContext {
  public:
    CastExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *LPAREN();
    TypeSpecContext *typeSpec();
    antlr4::tree::TerminalNode *RPAREN();
    CondExprContext *condExpr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  PostIncDecVarExprContext : public CondExprContext {
  public:
    PostIncDecVarExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *INC();
    antlr4::tree::TerminalNode *DEC();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  StringLitExprContext : public CondExprContext {
  public:
    StringLitExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *STRINGLIT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  PreIncDecIndexExprContext : public CondExprContext {
  public:
    PreIncDecIndexExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    CParser::ExprContext *exprContext = nullptr;
    std::vector<ExprContext *> idx;
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *INC();
    antlr4::tree::TerminalNode *DEC();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ParenExprContext : public CondExprContext {
  public:
    ParenExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *LPAREN();
    ExprContext *expr();
    antlr4::tree::TerminalNode *RPAREN();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  BitXorExprContext : public CondExprContext {
  public:
    BitXorExprContext(CondExprContext *ctx);

    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *CARET();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  FuncPtrCastExprContext : public CondExprContext {
  public:
    FuncPtrCastExprContext(CondExprContext *ctx);

    std::vector<antlr4::tree::TerminalNode *> LPAREN();
    antlr4::tree::TerminalNode* LPAREN(size_t i);
    ReturnTypeSpecContext *returnTypeSpec();
    antlr4::tree::TerminalNode *STAR();
    std::vector<antlr4::tree::TerminalNode *> RPAREN();
    antlr4::tree::TerminalNode* RPAREN(size_t i);
    CondExprContext *condExpr();
    FuncPtrParamTypeListContext *funcPtrParamTypeList();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  MemberCallPtrExprContext : public CondExprContext {
  public:
    MemberCallPtrExprContext(CondExprContext *ctx);

    CParser::CondExprContext *base = nullptr;
    antlr4::Token *name = nullptr;
    antlr4::tree::TerminalNode *ARROW();
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *IDENT();
    ArgListContext *argList();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  PostIncDecDerefExprContext : public CondExprContext {
  public:
    PostIncDecDerefExprContext(CondExprContext *ctx);

    CParser::CondExprContext *ptr = nullptr;
    antlr4::Token *op = nullptr;
    antlr4::tree::TerminalNode *STAR();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *INC();
    antlr4::tree::TerminalNode *DEC();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  UnaryExprContext : public CondExprContext {
  public:
    UnaryExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *MINUS();
    antlr4::tree::TerminalNode *BANG();
    antlr4::tree::TerminalNode *TILDE();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  PostIncDecIndexExprContext : public CondExprContext {
  public:
    PostIncDecIndexExprContext(CondExprContext *ctx);

    CParser::ExprContext *exprContext = nullptr;
    std::vector<ExprContext *> idx;
    antlr4::Token *op = nullptr;
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *INC();
    antlr4::tree::TerminalNode *DEC();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  TernaryExprContext : public CondExprContext {
  public:
    TernaryExprContext(CondExprContext *ctx);

    CParser::CondExprContext *cond = nullptr;
    CParser::ExprContext *then = nullptr;
    CParser::CondExprContext *els = nullptr;
    antlr4::tree::TerminalNode *QUESTION();
    antlr4::tree::TerminalNode *COLON();
    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  MulExprContext : public CondExprContext {
  public:
    MulExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *STAR();
    antlr4::tree::TerminalNode *SLASH();
    antlr4::tree::TerminalNode *PERCENT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  MemberAccessExprContext : public CondExprContext {
  public:
    MemberAccessExprContext(CondExprContext *ctx);

    CParser::CondExprContext *base = nullptr;
    antlr4::Token *name = nullptr;
    CParser::ExprContext *idx = nullptr;
    antlr4::tree::TerminalNode *DOT();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  CallExprContext : public CondExprContext {
  public:
    CallExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    ArgListContext *argList();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  RelExprContext : public CondExprContext {
  public:
    RelExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *LT();
    antlr4::tree::TerminalNode *LE();
    antlr4::tree::TerminalNode *GT();
    antlr4::tree::TerminalNode *GE();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  BitAndExprContext : public CondExprContext {
  public:
    BitAndExprContext(CondExprContext *ctx);

    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *AMP();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  FloatNumExprContext : public CondExprContext {
  public:
    FloatNumExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *FLOAT_NUMBER();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  CharExprContext : public CondExprContext {
  public:
    CharExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *CHARLIT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  MemberCallExprContext : public CondExprContext {
  public:
    MemberCallExprContext(CondExprContext *ctx);

    CParser::CondExprContext *base = nullptr;
    antlr4::Token *name = nullptr;
    antlr4::tree::TerminalNode *DOT();
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *IDENT();
    ArgListContext *argList();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  SizeofTypeExprContext : public CondExprContext {
  public:
    SizeofTypeExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *SIZEOF_KW();
    antlr4::tree::TerminalNode *LPAREN();
    TypeSpecContext *typeSpec();
    antlr4::tree::TerminalNode *RPAREN();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AddrOfExprContext : public CondExprContext {
  public:
    AddrOfExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *AMP();
    CondExprContext *condExpr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  OrExprContext : public CondExprContext {
  public:
    OrExprContext(CondExprContext *ctx);

    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *OROR();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  MemberAccessPtrExprContext : public CondExprContext {
  public:
    MemberAccessPtrExprContext(CondExprContext *ctx);

    CParser::CondExprContext *base = nullptr;
    antlr4::Token *name = nullptr;
    CParser::ExprContext *idx = nullptr;
    antlr4::tree::TerminalNode *ARROW();
    CondExprContext *condExpr();
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *LBRACK();
    antlr4::tree::TerminalNode *RBRACK();
    ExprContext *expr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  CallPtrExprContext : public CondExprContext {
  public:
    CallPtrExprContext(CondExprContext *ctx);

    std::vector<antlr4::tree::TerminalNode *> LPAREN();
    antlr4::tree::TerminalNode* LPAREN(size_t i);
    ExprContext *expr();
    std::vector<antlr4::tree::TerminalNode *> RPAREN();
    antlr4::tree::TerminalNode* RPAREN(size_t i);
    ArgListContext *argList();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  NumExprContext : public CondExprContext {
  public:
    NumExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *NUMBER();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  ShiftExprContext : public CondExprContext {
  public:
    ShiftExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *SHL();
    antlr4::tree::TerminalNode *SHR();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  IndexExprContext : public CondExprContext {
  public:
    IndexExprContext(CondExprContext *ctx);

    CParser::ExprContext *exprContext = nullptr;
    std::vector<ExprContext *> idx;
    antlr4::tree::TerminalNode *IDENT();
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  PreIncDecVarExprContext : public CondExprContext {
  public:
    PreIncDecVarExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    antlr4::tree::TerminalNode *IDENT();
    antlr4::tree::TerminalNode *INC();
    antlr4::tree::TerminalNode *DEC();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  VarExprContext : public CondExprContext {
  public:
    VarExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *IDENT();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  EqExprContext : public CondExprContext {
  public:
    EqExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *EQ();
    antlr4::tree::TerminalNode *NE();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  BitOrExprContext : public CondExprContext {
  public:
    BitOrExprContext(CondExprContext *ctx);

    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *PIPE();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AddExprContext : public CondExprContext {
  public:
    AddExprContext(CondExprContext *ctx);

    antlr4::Token *op = nullptr;
    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *PLUS();
    antlr4::tree::TerminalNode *MINUS();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  DerefExprContext : public CondExprContext {
  public:
    DerefExprContext(CondExprContext *ctx);

    antlr4::tree::TerminalNode *STAR();
    CondExprContext *condExpr();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  IndexPtrExprContext : public CondExprContext {
  public:
    IndexPtrExprContext(CondExprContext *ctx);

    CParser::ExprContext *ptr = nullptr;
    CParser::ExprContext *exprContext = nullptr;
    std::vector<ExprContext *> idx;
    antlr4::tree::TerminalNode *LPAREN();
    antlr4::tree::TerminalNode *RPAREN();
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);
    std::vector<antlr4::tree::TerminalNode *> LBRACK();
    antlr4::tree::TerminalNode* LBRACK(size_t i);
    std::vector<antlr4::tree::TerminalNode *> RBRACK();
    antlr4::tree::TerminalNode* RBRACK(size_t i);

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  class  AndExprContext : public CondExprContext {
  public:
    AndExprContext(CondExprContext *ctx);

    std::vector<CondExprContext *> condExpr();
    CondExprContext* condExpr(size_t i);
    antlr4::tree::TerminalNode *ANDAND();

    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
  };

  CondExprContext* condExpr();
  CondExprContext* condExpr(int precedence);
  class  ArgListContext : public antlr4::ParserRuleContext {
  public:
    ArgListContext(antlr4::ParserRuleContext *parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ExprContext *> expr();
    ExprContext* expr(size_t i);
    std::vector<antlr4::tree::TerminalNode *> COMMA();
    antlr4::tree::TerminalNode* COMMA(size_t i);


    virtual std::any accept(antlr4::tree::ParseTreeVisitor *visitor) override;
   
  };

  ArgListContext* argList();


  bool sempred(antlr4::RuleContext *_localctx, size_t ruleIndex, size_t predicateIndex) override;

  bool condExprSempred(CondExprContext *_localctx, size_t predicateIndex);

  // By default the static state used to implement the parser is lazily initialized during the first
  // call to the constructor. You can call this function if you wish to initialize the static state
  // ahead of time.
  static void initialize();

private:
};

