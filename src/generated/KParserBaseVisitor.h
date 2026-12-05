
// Generated from KParser.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"
#include "KParserVisitor.h"


/**
 * This class provides an empty implementation of KParserVisitor, which can be
 * extended to create a visitor which only needs to handle a subset of the available methods.
 */
class  KParserBaseVisitor : public KParserVisitor {
public:

  virtual std::any visitProgram(KParser::ProgramContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExternalDecl(KParser::ExternalDeclContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitClassDecl(KParser::ClassDeclContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypeParams(KParser::TypeParamsContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitClassMember(KParser::ClassMemberContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDeclaration(KParser::DeclarationContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitInitDeclarator(KParser::InitDeclaratorContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitInitializer(KParser::InitializerContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArrayInit(KParser::ArrayInitContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitDeclarator(KParser::DeclaratorContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypeSpec(KParser::TypeSpecContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitFunctionDef(KParser::FunctionDefContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitScalarType(KParser::ScalarTypeContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitNamedType(KParser::NamedTypeContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypeArgs(KParser::TypeArgsContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitReturnType(KParser::ReturnTypeContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParamList(KParser::ParamListContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParam(KParser::ParamContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitBlock(KParser::BlockContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitBlockItem(KParser::BlockItemContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitBlockStatement(KParser::BlockStatementContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitIfStatement(KParser::IfStatementContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitForeachStatement(KParser::ForeachStatementContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitReturnStatement(KParser::ReturnStatementContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitAsmStatement(KParser::AsmStatementContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExprStatement(KParser::ExprStatementContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitIfStmt(KParser::IfStmtContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitForeachStmt(KParser::ForeachStmtContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitExpr(KParser::ExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitAssign(KParser::AssignContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitPlainTernary(KParser::PlainTernaryContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitAssignOp(KParser::AssignOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTernary(KParser::TernaryContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitMulDivMod(KParser::MulDivModContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnaryBinary(KParser::UnaryBinaryContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitLogicalAnd(KParser::LogicalAndContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitAddSub(KParser::AddSubContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitRelational(KParser::RelationalContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitLogicalOr(KParser::LogicalOrContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitEquality(KParser::EqualityContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitUnaryOp(KParser::UnaryOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSizeofTypeExpr(KParser::SizeofTypeExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitSizeofExprExpr(KParser::SizeofExprExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCastExpr(KParser::CastExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitPostfixUnary(KParser::PostfixUnaryContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitPostfix(KParser::PostfixContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitIndexOp(KParser::IndexOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitMemberOp(KParser::MemberOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitCallOp(KParser::CallOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitPostIncOp(KParser::PostIncOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitPostDecOp(KParser::PostDecOpContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitArgList(KParser::ArgListContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitThisExpr(KParser::ThisExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitIdentExpr(KParser::IdentExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitIntLitExpr(KParser::IntLitExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitParenExpr(KParser::ParenExprContext *ctx) override {
    return visitChildren(ctx);
  }

  virtual std::any visitTypeName(KParser::TypeNameContext *ctx) override {
    return visitChildren(ctx);
  }


};

