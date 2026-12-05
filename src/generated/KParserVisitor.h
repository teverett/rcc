
// Generated from KParser.g4 by ANTLR 4.13.2

#pragma once


#include "antlr4-runtime.h"
#include "KParser.h"



/**
 * This class defines an abstract visitor for a parse tree
 * produced by KParser.
 */
class  KParserVisitor : public antlr4::tree::AbstractParseTreeVisitor {
public:

  /**
   * Visit parse trees produced by KParser.
   */
    virtual std::any visitProgram(KParser::ProgramContext *context) = 0;

    virtual std::any visitExternalDecl(KParser::ExternalDeclContext *context) = 0;

    virtual std::any visitClassDecl(KParser::ClassDeclContext *context) = 0;

    virtual std::any visitTypeParams(KParser::TypeParamsContext *context) = 0;

    virtual std::any visitClassMember(KParser::ClassMemberContext *context) = 0;

    virtual std::any visitDeclaration(KParser::DeclarationContext *context) = 0;

    virtual std::any visitInitDeclarator(KParser::InitDeclaratorContext *context) = 0;

    virtual std::any visitInitializer(KParser::InitializerContext *context) = 0;

    virtual std::any visitArrayInit(KParser::ArrayInitContext *context) = 0;

    virtual std::any visitDeclarator(KParser::DeclaratorContext *context) = 0;

    virtual std::any visitTypeSpec(KParser::TypeSpecContext *context) = 0;

    virtual std::any visitFunctionDef(KParser::FunctionDefContext *context) = 0;

    virtual std::any visitScalarType(KParser::ScalarTypeContext *context) = 0;

    virtual std::any visitNamedType(KParser::NamedTypeContext *context) = 0;

    virtual std::any visitTypeArgs(KParser::TypeArgsContext *context) = 0;

    virtual std::any visitReturnType(KParser::ReturnTypeContext *context) = 0;

    virtual std::any visitParamList(KParser::ParamListContext *context) = 0;

    virtual std::any visitParam(KParser::ParamContext *context) = 0;

    virtual std::any visitBlock(KParser::BlockContext *context) = 0;

    virtual std::any visitBlockItem(KParser::BlockItemContext *context) = 0;

    virtual std::any visitBlockStatement(KParser::BlockStatementContext *context) = 0;

    virtual std::any visitIfStatement(KParser::IfStatementContext *context) = 0;

    virtual std::any visitForeachStatement(KParser::ForeachStatementContext *context) = 0;

    virtual std::any visitReturnStatement(KParser::ReturnStatementContext *context) = 0;

    virtual std::any visitAsmStatement(KParser::AsmStatementContext *context) = 0;

    virtual std::any visitExprStatement(KParser::ExprStatementContext *context) = 0;

    virtual std::any visitIfStmt(KParser::IfStmtContext *context) = 0;

    virtual std::any visitForeachStmt(KParser::ForeachStmtContext *context) = 0;

    virtual std::any visitExpr(KParser::ExprContext *context) = 0;

    virtual std::any visitAssign(KParser::AssignContext *context) = 0;

    virtual std::any visitPlainTernary(KParser::PlainTernaryContext *context) = 0;

    virtual std::any visitAssignOp(KParser::AssignOpContext *context) = 0;

    virtual std::any visitTernary(KParser::TernaryContext *context) = 0;

    virtual std::any visitMulDivMod(KParser::MulDivModContext *context) = 0;

    virtual std::any visitUnaryBinary(KParser::UnaryBinaryContext *context) = 0;

    virtual std::any visitLogicalAnd(KParser::LogicalAndContext *context) = 0;

    virtual std::any visitAddSub(KParser::AddSubContext *context) = 0;

    virtual std::any visitRelational(KParser::RelationalContext *context) = 0;

    virtual std::any visitLogicalOr(KParser::LogicalOrContext *context) = 0;

    virtual std::any visitEquality(KParser::EqualityContext *context) = 0;

    virtual std::any visitUnaryOp(KParser::UnaryOpContext *context) = 0;

    virtual std::any visitSizeofTypeExpr(KParser::SizeofTypeExprContext *context) = 0;

    virtual std::any visitSizeofExprExpr(KParser::SizeofExprExprContext *context) = 0;

    virtual std::any visitCastExpr(KParser::CastExprContext *context) = 0;

    virtual std::any visitPostfixUnary(KParser::PostfixUnaryContext *context) = 0;

    virtual std::any visitPostfix(KParser::PostfixContext *context) = 0;

    virtual std::any visitIndexOp(KParser::IndexOpContext *context) = 0;

    virtual std::any visitMemberOp(KParser::MemberOpContext *context) = 0;

    virtual std::any visitCallOp(KParser::CallOpContext *context) = 0;

    virtual std::any visitPostIncOp(KParser::PostIncOpContext *context) = 0;

    virtual std::any visitPostDecOp(KParser::PostDecOpContext *context) = 0;

    virtual std::any visitArgList(KParser::ArgListContext *context) = 0;

    virtual std::any visitThisExpr(KParser::ThisExprContext *context) = 0;

    virtual std::any visitIdentExpr(KParser::IdentExprContext *context) = 0;

    virtual std::any visitIntLitExpr(KParser::IntLitExprContext *context) = 0;

    virtual std::any visitParenExpr(KParser::ParenExprContext *context) = 0;

    virtual std::any visitTypeName(KParser::TypeNameContext *context) = 0;


};

