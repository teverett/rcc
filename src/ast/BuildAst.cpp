#include "BuildAst.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

#include "AsmCheck.h"

namespace rcc {

namespace {

// An enum's tags/constants are resolved entirely here, immediately, at
// every use (see the VarExprContext case in buildExpr, and
// resolveConstOrEnum below for the handful of other spots - a static
// local's/global's initializer, a 'case' label - that take a compile-time
// constant rather than a general expr): Program/IR/every backend never
// see 'enum' in any form, since a member is just an int and 'enum Tag'
// itself resolves to plain Int (see buildBaseType's EnumTypeContext case).
// Reset at the start of every buildProgram() call - each source file gets
// its own call (see main.cpp's parseAndMergeFile), and main.cpp only ever
// calls buildProgram() sequentially, never concurrently - so a later
// file's enum never collides with, or is visible to, an earlier one's.
std::unordered_map<std::string, long> g_enumConstants;
std::unordered_set<std::string> g_enumTags;

[[noreturn]] void err(antlr4::ParserRuleContext *ctx, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(ctx->getStart()->getLine()) + ": " + msg);
}

ExprPtr buildExpr(CParser::ExprContext *ctx);

// A decimal digit string's value as the raw 64-bit pattern `Expr::intValue`/callers store it
// in - parsed unsigned so a literal up to 2^64-1 (e.g. an `ULL` one past `LONG_MAX`) wraps the
// same way C itself defines it, instead of `std::stol`'s signed range rejecting it outright.
long parseDigits(const std::string &text, antlr4::ParserRuleContext *ctx, const char *what, int base = 10) {
    unsigned long long v = 0;
    try {
        v = std::stoull(text, nullptr, base);
    } catch (const std::out_of_range &) {
        err(ctx, std::string(what) + " '" + text + "' is too large to represent in 64 bits");
    }
    return static_cast<long>(v);
}

// `size=`/`addr=`/array-initializer NUMBERs are untyped compiler-internal
// integers and reject an integer suffix, unlike a general NUMBER token.
// Hex (0x...) and octal (leading 0) spellings mean what they do in C.
long parsePlainNumber(antlr4::Token *tok, antlr4::ParserRuleContext *ctx, const char *what) {
    std::string text = tok->getText();
    bool isHex = text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
    for (size_t i = isHex ? 2 : 0; i < text.size(); i++) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        if (isHex ? !std::isxdigit(ch) : !std::isdigit(ch)) {
            err(ctx, std::string(what) + " may not have a 'u'/'l' integer suffix");
        }
    }
    return parseDigits(text, ctx, what, 0);
}

// `('[' dims+=NUMBER ']')+`: one or more dimension sizes on an array
// declarator (`int a[3][4];` -> {3,4}). Returns each dimension and their
// product (the flat element count every existing single-dimension array
// already stores as arraySize).
std::pair<std::vector<int>, int> parseArrayDims(const std::vector<antlr4::Token *> &dimTokens,
                                                 antlr4::ParserRuleContext *ctx, const char *what) {
    std::vector<int> dims;
    long product = 1;
    for (auto *tok : dimTokens) {
        long d = parsePlainNumber(tok, ctx, what);
        if (d <= 0) err(ctx, std::string(what) + " must be a positive integer");
        dims.push_back(static_cast<int>(d));
        product *= d;
    }
    return {dims, static_cast<int>(product)};
}

// Resolves a value that's either a plain (optionally negated) NUMBER or
// an already-declared enum constant's bare name - the handful of
// compile-time-constant positions (a global/static-local initializer, a
// 'case' label) that take a literal NUMBER also take an enum constant's
// name the same way. Exactly one of numTok/identTok is non-null, per the
// grammar alternative that called this.
long resolveConstOrEnum(antlr4::Token *numTok, antlr4::Token *signTok, antlr4::Token *identTok,
                        antlr4::ParserRuleContext *ctx, const char *what) {
    if (identTok != nullptr) {
        auto it = g_enumConstants.find(identTok->getText());
        if (it == g_enumConstants.end()) {
            err(ctx, std::string(what) + " '" + identTok->getText() + "' isn't a known enum constant");
        }
        return it->second;
    }
    long value = parsePlainNumber(numTok, ctx, what);
    if (signTok != nullptr) value = -value;
    return value;
}

// Splits a FLOAT_NUMBER token's text into its value and its type (Float if
// it ends in 'f'/'F', Double otherwise - ISO C's own default-is-double
// rule for an unsuffixed floating-constant). No 'l'/'L' (long double)
// suffix exists in this subset's grammar at all, so there's nothing else
// to check here, unlike parseNumberSuffix()'s integer counterpart.
void parseFloatLiteral(const std::string &text, double &value, Type &type) {
    bool isFloat = !text.empty() && (text.back() == 'f' || text.back() == 'F');
    std::string digits = isFloat ? text.substr(0, text.size() - 1) : text;
    value = std::strtod(digits.c_str(), nullptr);
    type = Type{isFloat ? BaseType::Float : BaseType::Double, false};
}

// Resolves a static/global scalar initializer: a plain (optionally
// negated) NUMBER or FLOAT_NUMBER, or an already-declared enum constant's
// bare name. Exactly one of valTok/identTok is non-null, per the grammar
// alternative that called this; valTok's own token type (NUMBER vs
// FLOAT_NUMBER - both come through the same set-labeled `val=` field)
// picks int vs float.
struct ConstInit {
    bool isFloat = false;
    long intValue = 0;
    double floatValue = 0;
    Type floatType;  // valid only when isFloat - Float or Double, per the literal's own suffix
};

ConstInit resolveConstOrEnumInit(antlr4::Token *valTok, antlr4::Token *signTok, antlr4::Token *identTok,
                                 antlr4::ParserRuleContext *ctx, const char *what) {
    if (identTok != nullptr) {
        auto it = g_enumConstants.find(identTok->getText());
        if (it == g_enumConstants.end()) {
            err(ctx, std::string(what) + " '" + identTok->getText() + "' isn't a known enum constant");
        }
        return {false, it->second, 0, Type{}};
    }
    if (valTok->getType() == CParser::FLOAT_NUMBER) {
        double value;
        Type type;
        parseFloatLiteral(valTok->getText(), value, type);
        if (signTok != nullptr) value = -value;
        return {true, 0, value, type};
    }
    long value = parsePlainNumber(valTok, ctx, what);
    if (signTok != nullptr) value = -value;
    return {false, value, 0, Type{}};
}

// Parses a NUMBER token's integer suffix (ISO C spelling: u/U once, l/L
// zero to two times, not mixed case) into the literal's Type.
Type parseNumberSuffix(const std::string &suffix, antlr4::ParserRuleContext *ctx) {
    bool isUnsigned = false;
    int longCount = 0;
    char longChar = 0;
    for (char ch : suffix) {
        if (ch == 'u' || ch == 'U') {
            if (isUnsigned) err(ctx, "invalid integer suffix '" + suffix + "' - 'u'/'U' given twice");
            isUnsigned = true;
        } else if (ch == 'l' || ch == 'L') {
            if (longCount == 2) err(ctx, "invalid integer suffix '" + suffix + "' - at most 'll'/'LL' is allowed");
            if (longCount == 1 && ch != longChar) {
                err(ctx, "invalid integer suffix '" + suffix + "' - 'll'/'LL' must not mix case");
            }
            longChar = ch;
            longCount++;
        } else {
            err(ctx, "invalid integer suffix '" + suffix + "'");
        }
    }
    BaseType base = longCount == 2 ? BaseType::LongLong : longCount == 1 ? BaseType::Long : BaseType::Int;
    return Type{base, isUnsigned};
}

// Splits a NUMBER token's text into its digits and its suffix, and
// returns both the parsed value and the suffix's Type.
void parseIntLiteral(const std::string &text, antlr4::ParserRuleContext *ctx, long &value, Type &type) {
    size_t digitsEnd = 0;
    bool isHex = text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
    if (isHex) {
        digitsEnd = 2;
        while (digitsEnd < text.size() && std::isxdigit(static_cast<unsigned char>(text[digitsEnd]))) digitsEnd++;
    } else {
        while (digitsEnd < text.size() && text[digitsEnd] >= '0' && text[digitsEnd] <= '9') digitsEnd++;
    }
    // Base 0 makes stoull auto-detect the same 0x/0/decimal prefixing the lexer's NUMBER rule admits.
    value = parseDigits(text.substr(0, digitsEnd), ctx, "an integer literal", 0);
    type = parseNumberSuffix(text.substr(digitsEnd), ctx);
}

int hexDigitValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    return std::tolower(static_cast<unsigned char>(c)) - 'a' + 10;
}

// Strips the surrounding quotes from a STRINGLIT token and resolves its
// escapes; the grammar admits only \\ \" \n \t \r, an octal escape (\ooo,
// 1-3 octal digits), or a hex escape (\xhh..., one or more hex digits), so
// no other case can occur here. Both numeric forms truncate to the low 8
// bits (this is a byte string), same as ISO C's own overflow behavior for
// an escape value wider than a `char`.
std::string decodeStringLit(const std::string &raw) {
    std::string out;
    out.reserve(raw.size());
    for (size_t i = 1; i + 1 < raw.size(); i++) {
        char c = raw[i];
        if (c != '\\') {
            out.push_back(c);
            continue;
        }
        i++;
        switch (raw[i]) {
            case 'n':
                out.push_back('\n');
                break;
            case 't':
                out.push_back('\t');
                break;
            case 'r':
                out.push_back('\r');
                break;
            case 'x': {
                unsigned value = 0;
                i++;
                while (i + 1 < raw.size() && std::isxdigit(static_cast<unsigned char>(raw[i]))) {
                    value = value * 16 + static_cast<unsigned>(hexDigitValue(raw[i]));
                    i++;
                }
                i--;
                out.push_back(static_cast<char>(static_cast<unsigned char>(value)));
                break;
            }
            default:
                if (raw[i] >= '0' && raw[i] <= '7') {
                    unsigned value = 0;
                    int digits = 0;
                    while (digits < 3 && i + 1 < raw.size() && raw[i] >= '0' && raw[i] <= '7') {
                        value = value * 8 + static_cast<unsigned>(raw[i] - '0');
                        i++;
                        digits++;
                    }
                    i--;
                    out.push_back(static_cast<char>(static_cast<unsigned char>(value)));
                } else {
                    out.push_back(raw[i]);  // \\ or \" - the backslash itself is dropped
                }
                break;
        }
    }
    return out;
}

Type buildBaseType(CParser::BaseTypeSpecContext *ctx) {
    bool isUnsigned = false;
    if (auto *c = dynamic_cast<CParser::CharTypeContext *>(ctx)) {
        isUnsigned = c->UNSIGNED_KW() != nullptr;
        return Type{BaseType::Char, isUnsigned};
    }
    if (auto *c = dynamic_cast<CParser::ShortTypeContext *>(ctx)) {
        isUnsigned = c->UNSIGNED_KW() != nullptr;
        return Type{BaseType::Short, isUnsigned};
    }
    if (auto *c = dynamic_cast<CParser::IntTypeContext *>(ctx)) {
        isUnsigned = c->UNSIGNED_KW() != nullptr;
        return Type{BaseType::Int, isUnsigned};
    }
    if (auto *c = dynamic_cast<CParser::LongLongTypeContext *>(ctx)) {
        isUnsigned = c->UNSIGNED_KW() != nullptr;
        return Type{BaseType::LongLong, isUnsigned};
    }
    if (auto *c = dynamic_cast<CParser::LongTypeContext *>(ctx)) {
        isUnsigned = c->UNSIGNED_KW() != nullptr;
        return Type{BaseType::Long, isUnsigned};
    }
    if (auto *c = dynamic_cast<CParser::SignedOrUnsignedTypeContext *>(ctx)) {
        isUnsigned = c->UNSIGNED_KW() != nullptr;
        return Type{BaseType::Int, isUnsigned};
    }
    if (dynamic_cast<CParser::FloatTypeContext *>(ctx) != nullptr) {
        return Type{BaseType::Float, false};
    }
    if (dynamic_cast<CParser::DoubleTypeContext *>(ctx) != nullptr) {
        return Type{BaseType::Double, false};
    }
    if (auto *c = dynamic_cast<CParser::StructTypeContext *>(ctx)) {
        // Only the tag is recorded here - this layer has no TypeWidths, so
        // size/alignment resolution (and checking the tag is actually
        // defined) happens later, in IRBuilder's resolveStructType().
        Type t(BaseType::Struct);
        t.structTag = c->IDENT()->getText();
        return t;
    }
    if (auto *c = dynamic_cast<CParser::UnionTypeContext *>(ctx)) {
        // Same deferred resolution as StructTypeContext above - and the
        // same structTag field, since a struct and a union share one tag
        // namespace (see grammar/c/CParser.g4's own structDecl comment).
        Type t(BaseType::Union);
        t.structTag = c->IDENT()->getText();
        return t;
    }
    if (auto *c = dynamic_cast<CParser::EnumTypeContext *>(ctx)) {
        const std::string &tag = c->IDENT()->getText();
        if (!g_enumTags.count(tag)) {
            err(ctx, "use of undefined 'enum " + tag +
                         "' (a tag must be fully defined, textually, before any use of it)");
        }
        return Type{BaseType::Int, false};
    }
    err(ctx, "internal: unhandled baseTypeSpec alternative");
}

Type buildType(CParser::TypeSpecContext *ctx) {
    // typeSpec's second alternative ('void' '*'+) has no baseTypeSpec of its
    // own - see grammar/c/CParser.g4's own comment on it.
    if (ctx->baseTypeSpec() == nullptr) {
        Type t(BaseType::Void);
        t.ptrDepth = static_cast<int>(ctx->STAR().size());
        return t;
    }
    Type t = buildBaseType(ctx->baseTypeSpec());
    t.ptrDepth = static_cast<int>(ctx->STAR().size());
    return t;
}

// A function's return type: 'void' sets `isVoid` and leaves `type`
// default-constructed (unused by callers in that case).
void buildReturnType(CParser::ReturnTypeSpecContext *ctx, Type &type, bool &isVoid) {
    if (ctx->typeSpec()) {
        type = buildType(ctx->typeSpec());
        isVoid = false;
    } else {
        isVoid = true;
    }
}

// A function-pointer declarator's (local/param/struct-member) own Type:
// the declared return type (BaseType::Void for a 'void'-returning one),
// one pointer level further up - a plain, untyped pointer value same as
// every other function address already is in this subset (see IR.h's
// ExprKind::CallPtr). `paramCtx`'s types are each built only to validate
// they parse to a real type (e.g. an enum tag check) - like CallPtr's own
// callee, the pointer's declared parameter signature isn't retained or
// enforced anywhere past this point.
Type buildFuncPtrType(CParser::ReturnTypeSpecContext *retCtx, CParser::FuncPtrParamTypeListContext *paramCtx) {
    Type t;
    bool isVoidRet = false;
    buildReturnType(retCtx, t, isVoidRet);
    if (isVoidRet) t = Type(BaseType::Void);
    t.ptrDepth += 1;
    if (paramCtx) {
        for (auto *ts : paramCtx->typeSpec()) buildType(ts);
    }
    return t;
}

Param buildParam(CParser::ParamContext *ctx) {
    if (ctx->returnTypeSpec()) {
        return Param{ctx->IDENT()->getText(), buildFuncPtrType(ctx->returnTypeSpec(), ctx->funcPtrParamTypeList()),
                     ctx->cst != nullptr, ctx->reg != nullptr, ctx->vol != nullptr};
    }
    return Param{ctx->IDENT()->getText(), buildType(ctx->typeSpec()), ctx->cst != nullptr, ctx->reg != nullptr,
                 ctx->vol != nullptr};
}

std::vector<ArrayInitElem> buildArrayInit(CParser::ArrayInitContext *ctx) {
    std::vector<ArrayInitElem> values;
    if (!ctx) return values;
    for (auto *elem : ctx->elem) {
        ArrayInitElem e;
        if (auto *num = dynamic_cast<CParser::NumArrayElemContext *>(elem)) {
            if (num->FLOAT_NUMBER() != nullptr) {
                e.isFloat = true;
                Type type;
                parseFloatLiteral(num->FLOAT_NUMBER()->getText(), e.floatValue, type);
                if (num->sign) e.floatValue = -e.floatValue;
            } else {
                e.value = parsePlainNumber(num->NUMBER()->getSymbol(), num, "an array initializer element");
                if (num->sign) e.value = -e.value;
            }
        } else if (auto *sym = dynamic_cast<CParser::SymArrayElemContext *>(elem)) {
            e.isSymbol = true;
            e.symbolName = sym->IDENT()->getText();
        }
        values.push_back(std::move(e));
    }
    return values;
}

void padArrayInit(std::vector<ArrayInitElem> &values, int size, antlr4::ParserRuleContext *ctx) {
    if (static_cast<int>(values.size()) > size) {
        err(ctx, "array initializer has more elements (" + std::to_string(values.size()) +
                     ") than the array's declared size (" + std::to_string(size) + ")");
    }
    values.resize(size);  // default ArrayInitElem is a literal 0
}

ExprPtr buildCondExpr(CParser::CondExprContext *ctx);
ExprPtr buildExpr(CParser::ExprContext *ctx);
StmtPtr buildStmt(CParser::StatementContext *ctx);
StmtPtr buildSimpleStmt(CParser::SimpleStmtContext *ctx);
ExprPtr makeIncDec(antlr4::ParserRuleContext *ctx, const std::string &opToken, bool yieldOld);

// `('[' idx+=expr ']')+` subscripts on an Index/Assign/CompoundAssign
// target: `lhs` always holds the first (the one-dimensional case every
// existing consumer already expects), and `indices` additionally holds
// every subscript, in order, only when there's more than one.
void buildIndices(const std::vector<CParser::ExprContext *> &idxCtxs, Expr &e) {
    e.lhs = buildExpr(idxCtxs[0]);
    if (idxCtxs.size() > 1) {
        for (auto *idxCtx : idxCtxs) e.indices.push_back(buildExpr(idxCtx));
    }
}

ExprPtr makeBinary(antlr4::ParserRuleContext *ctx, const std::string &op, ExprPtr lhs, ExprPtr rhs) {
    auto e = std::make_unique<Expr>();
    e->kind = ExprKind::Binary;
    e->line = ctx->getStart()->getLine();
    e->op = op;
    e->lhs = std::move(lhs);
    e->rhs = std::move(rhs);
    return e;
}

ExprPtr makeDeref(antlr4::ParserRuleContext *ctx, ExprPtr operand) {
    auto e = std::make_unique<Expr>();
    e->kind = ExprKind::Unary;
    e->line = ctx->getStart()->getLine();
    e->op = "*";
    e->rhs = std::move(operand);
    return e;
}

// IndexPtrExprContext/AssignIndexPtrExprContext's own shared desugaring: '(base)[i][j]...' on
// a computed (not declared-array) pointer value means exactly what real C's own
// '*(*(base+i)+j)...' does - there's no declared array shape here to combine multiple
// subscripts against the way a real multi-dimensional array's IndexExprContext does, only a
// computed pointer, so each bracket is its own pointer-plus-offset dereference. Applies the
// first `count` indices this way; a read dereferences every one of them (count == idx.size()),
// while an assignment target leaves the very last one as a pointer-plus-offset address instead
// of also dereferencing it (count == idx.size() - 1 - see AssignIndexPtrExprContext below).
ExprPtr derefChain(antlr4::ParserRuleContext *ctx, ExprPtr base, const std::vector<CParser::ExprContext *> &idxCtxs,
                    size_t count) {
    for (size_t i = 0; i < count; ++i) {
        base = makeDeref(ctx, makeBinary(ctx, "+", std::move(base), buildExpr(idxCtxs[i])));
    }
    return base;
}

ExprPtr buildCondExpr(CParser::CondExprContext *ctx) {
    if (auto *c = dynamic_cast<CParser::PostIncDecVarExprContext *>(ctx)) {
        auto e = makeIncDec(c, c->op->getText(), /*yieldOld=*/true);
        e->kind = ExprKind::CompoundAssign;
        e->name = c->IDENT()->getText();
        return e;
    }
    if (auto *c = dynamic_cast<CParser::PostIncDecIndexExprContext *>(ctx)) {
        auto e = makeIncDec(c, c->op->getText(), /*yieldOld=*/true);
        e->kind = ExprKind::CompoundAssign;
        e->name = c->IDENT()->getText();
        buildIndices(c->idx, *e);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::PostIncDecDerefExprContext *>(ctx)) {
        auto e = makeIncDec(c, c->op->getText(), /*yieldOld=*/true);
        e->kind = ExprKind::CompoundDerefAssign;
        e->lhs = buildCondExpr(c->ptr);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::PreIncDecVarExprContext *>(ctx)) {
        auto e = makeIncDec(c, c->op->getText(), /*yieldOld=*/false);
        e->kind = ExprKind::CompoundAssign;
        e->name = c->IDENT()->getText();
        return e;
    }
    if (auto *c = dynamic_cast<CParser::PreIncDecIndexExprContext *>(ctx)) {
        auto e = makeIncDec(c, c->op->getText(), /*yieldOld=*/false);
        e->kind = ExprKind::CompoundAssign;
        e->name = c->IDENT()->getText();
        buildIndices(c->idx, *e);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::PreIncDecDerefExprContext *>(ctx)) {
        auto e = makeIncDec(c, c->op->getText(), /*yieldOld=*/false);
        e->kind = ExprKind::CompoundDerefAssign;
        e->lhs = buildCondExpr(c->ptr);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::TernaryExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Ternary;
        e->line = c->getStart()->getLine();
        e->lhs = buildCondExpr(c->cond);
        e->rhs = buildExpr(c->then);
        e->elseExpr = buildCondExpr(c->els);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::CallExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Call;
        e->line = c->getStart()->getLine();
        e->name = c->IDENT()->getText();
        if (auto *al = c->argList()) {
            for (auto *ae : al->expr()) e->args.push_back(buildExpr(ae));
        }
        return e;
    }
    if (auto *c = dynamic_cast<CParser::CallPtrExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::CallPtr;
        e->line = c->getStart()->getLine();
        e->lhs = buildExpr(c->expr());
        if (auto *al = c->argList()) {
            for (auto *ae : al->expr()) e->args.push_back(buildExpr(ae));
        }
        return e;
    }
    if (auto *c = dynamic_cast<CParser::IndexExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Index;
        e->line = c->getStart()->getLine();
        e->name = c->IDENT()->getText();
        buildIndices(c->idx, *e);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::IndexPtrExprContext *>(ctx)) {
        return derefChain(c, buildExpr(c->ptr), c->idx, c->idx.size());
    }
    if (auto *c = dynamic_cast<CParser::VarExprContext *>(ctx)) {
        std::string name = c->IDENT()->getText();
        auto enumIt = g_enumConstants.find(name);
        if (enumIt != g_enumConstants.end()) {
            auto e = std::make_unique<Expr>();
            e->kind = ExprKind::IntLit;
            e->line = c->getStart()->getLine();
            e->intValue = enumIt->second;
            return e;
        }
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Var;
        e->line = c->getStart()->getLine();
        e->name = std::move(name);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::NumExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::IntLit;
        e->line = c->getStart()->getLine();
        parseIntLiteral(c->NUMBER()->getText(), c, e->intValue, e->type);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::FloatNumExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::FloatLit;
        e->line = c->getStart()->getLine();
        parseFloatLiteral(c->FLOAT_NUMBER()->getText(), e->floatValue, e->type);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::CharExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::IntLit;
        e->line = c->getStart()->getLine();
        std::string text = c->CHARLIT()->getText();  // "'x'" or "'\n'" etc.
        // decodeStringLit() decodes CHARLIT_ESC the same way (see CLexer.g4's own comment);
        // CHARLIT always decodes to exactly one character.
        e->intValue = static_cast<unsigned char>(decodeStringLit(text)[0]);  // type stays plain int, as in C
        return e;
    }
    if (auto *c = dynamic_cast<CParser::StringLitExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::StringLit;
        e->line = c->getStart()->getLine();
        e->name = decodeStringLit(c->STRINGLIT()->getText());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::ParenExprContext *>(ctx)) {
        return buildExpr(c->expr());
    }
    if (auto *c = dynamic_cast<CParser::CastExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Cast;
        e->line = c->getStart()->getLine();
        e->type = buildType(c->typeSpec());
        e->rhs = buildCondExpr(c->condExpr());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::FuncPtrCastExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Cast;
        e->line = c->getStart()->getLine();
        e->type = buildFuncPtrType(c->returnTypeSpec(), c->funcPtrParamTypeList());
        e->rhs = buildCondExpr(c->condExpr());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::SizeofTypeExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Sizeof;
        e->line = c->getStart()->getLine();
        e->sizeofIsType = true;
        e->type = buildType(c->typeSpec());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::SizeofExprExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Sizeof;
        e->line = c->getStart()->getLine();
        e->sizeofIsType = false;
        e->rhs = buildExpr(c->expr());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::UnaryExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Unary;
        e->line = c->getStart()->getLine();
        e->op = c->op->getText();
        e->rhs = buildCondExpr(c->condExpr());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::DerefExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Unary;
        e->line = c->getStart()->getLine();
        e->op = "*";
        e->rhs = buildCondExpr(c->condExpr());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::AddrOfExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::Unary;
        e->line = c->getStart()->getLine();
        e->op = "&";
        e->rhs = buildCondExpr(c->condExpr());
        return e;
    }
    if (auto *c = dynamic_cast<CParser::MemberAccessExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::MemberAccess;
        e->line = c->getStart()->getLine();
        e->viaPointer = false;
        e->name = c->name->getText();
        e->lhs = buildCondExpr(c->base);
        if (c->idx) e->memberIndex = buildExpr(c->idx);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::MemberAccessPtrExprContext *>(ctx)) {
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::MemberAccess;
        e->line = c->getStart()->getLine();
        e->viaPointer = true;
        e->name = c->name->getText();
        e->lhs = buildCondExpr(c->base);
        if (c->idx) e->memberIndex = buildExpr(c->idx);
        return e;
    }
    // `o.fn(args)`/`p->fn(args)` - pure sugar for `(o.fn)(args)`/`(p->fn)(args)`:
    // the exact same ExprKind::CallPtr a parenthesized callee builds (see
    // CallPtrExprContext above), with `lhs` the member read itself (no
    // '[idx]' here - a function-pointer member is never itself an array).
    if (auto *c = dynamic_cast<CParser::MemberCallExprContext *>(ctx)) {
        auto callee = std::make_unique<Expr>();
        callee->kind = ExprKind::MemberAccess;
        callee->line = c->getStart()->getLine();
        callee->viaPointer = false;
        callee->name = c->name->getText();
        callee->lhs = buildCondExpr(c->base);
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::CallPtr;
        e->line = c->getStart()->getLine();
        e->lhs = std::move(callee);
        if (auto *al = c->argList()) {
            for (auto *ae : al->expr()) e->args.push_back(buildExpr(ae));
        }
        return e;
    }
    if (auto *c = dynamic_cast<CParser::MemberCallPtrExprContext *>(ctx)) {
        auto callee = std::make_unique<Expr>();
        callee->kind = ExprKind::MemberAccess;
        callee->line = c->getStart()->getLine();
        callee->viaPointer = true;
        callee->name = c->name->getText();
        callee->lhs = buildCondExpr(c->base);
        auto e = std::make_unique<Expr>();
        e->kind = ExprKind::CallPtr;
        e->line = c->getStart()->getLine();
        e->lhs = std::move(callee);
        if (auto *al = c->argList()) {
            for (auto *ae : al->expr()) e->args.push_back(buildExpr(ae));
        }
        return e;
    }
    if (auto *c = dynamic_cast<CParser::MulExprContext *>(ctx)) {
        return makeBinary(c, c->op->getText(), buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::AddExprContext *>(ctx)) {
        return makeBinary(c, c->op->getText(), buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::ShiftExprContext *>(ctx)) {
        return makeBinary(c, c->op->getText(), buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::RelExprContext *>(ctx)) {
        return makeBinary(c, c->op->getText(), buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::EqExprContext *>(ctx)) {
        return makeBinary(c, c->op->getText(), buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::BitAndExprContext *>(ctx)) {
        return makeBinary(c, "&", buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::BitXorExprContext *>(ctx)) {
        return makeBinary(c, "^", buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::BitOrExprContext *>(ctx)) {
        return makeBinary(c, "|", buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::AndExprContext *>(ctx)) {
        return makeBinary(c, "&&", buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    if (auto *c = dynamic_cast<CParser::OrExprContext *>(ctx)) {
        return makeBinary(c, "||", buildCondExpr(c->condExpr(0)), buildCondExpr(c->condExpr(1)));
    }
    err(ctx, "internal: unhandled condExpr alternative");
}

// Strips an assignOp token's trailing '=' ("+=" -> "+"), or returns ""
// for a bare '=' (plain, non-compound assignment).
std::string stripAssignEq(const std::string &opText) {
    if (opText == "=") return "";
    return opText.substr(0, opText.size() - 1);
}

ExprPtr buildExpr(CParser::ExprContext *ctx) {
    if (auto *c = dynamic_cast<CParser::AssignDerefExprContext *>(ctx)) {
        std::string op = stripAssignEq(c->op->getText());
        auto e = std::make_unique<Expr>();
        e->kind = op.empty() ? ExprKind::DerefAssign : ExprKind::CompoundDerefAssign;
        e->line = c->getStart()->getLine();
        e->op = op;
        e->lhs = buildCondExpr(c->ptr);
        e->rhs = buildExpr(c->val);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::AssignIndexExprContext *>(ctx)) {
        std::string op = stripAssignEq(c->op->getText());
        auto e = std::make_unique<Expr>();
        e->kind = op.empty() ? ExprKind::Assign : ExprKind::CompoundAssign;
        e->line = c->getStart()->getLine();
        e->op = op;
        e->name = c->IDENT()->getText();
        buildIndices(c->idx, *e);
        e->rhs = buildExpr(c->val);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::AssignParenDerefExprContext *>(ctx)) {
        std::string op = stripAssignEq(c->op->getText());
        auto e = std::make_unique<Expr>();
        e->kind = op.empty() ? ExprKind::DerefAssign : ExprKind::CompoundDerefAssign;
        e->line = c->getStart()->getLine();
        e->op = op;
        e->lhs = buildCondExpr(c->ptr);
        e->rhs = buildExpr(c->val);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::AssignIndexPtrExprContext *>(ctx)) {
        std::string op = stripAssignEq(c->op->getText());
        // Every index but the last dereferences (same desugaring as the read-side
        // IndexPtrExprContext above); the last one stays a plain pointer-plus-offset
        // address, which is exactly DerefAssign/CompoundDerefAssign's own `lhs`.
        ExprPtr base = derefChain(c, buildExpr(c->ptr), c->idx, c->idx.size() - 1);
        auto e = std::make_unique<Expr>();
        e->kind = op.empty() ? ExprKind::DerefAssign : ExprKind::CompoundDerefAssign;
        e->line = c->getStart()->getLine();
        e->op = op;
        e->lhs = makeBinary(c, "+", std::move(base), buildExpr(c->idx.back()));
        e->rhs = buildExpr(c->val);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::AssignExprContext *>(ctx)) {
        std::string op = stripAssignEq(c->op->getText());
        auto e = std::make_unique<Expr>();
        e->kind = op.empty() ? ExprKind::Assign : ExprKind::CompoundAssign;
        e->line = c->getStart()->getLine();
        e->op = op;
        e->name = c->IDENT()->getText();
        e->rhs = buildExpr(c->val);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::AssignMemberExprContext *>(ctx)) {
        std::string op = stripAssignEq(c->op->getText());
        auto e = std::make_unique<Expr>();
        e->kind = op.empty() ? ExprKind::MemberAssign : ExprKind::CompoundMemberAssign;
        e->line = c->getStart()->getLine();
        e->op = op;
        e->viaPointer = false;
        e->name = c->name->getText();
        e->lhs = buildCondExpr(c->base);
        if (c->idx) e->memberIndex = buildExpr(c->idx);
        e->rhs = buildExpr(c->val);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::AssignMemberPtrExprContext *>(ctx)) {
        std::string op = stripAssignEq(c->op->getText());
        auto e = std::make_unique<Expr>();
        e->kind = op.empty() ? ExprKind::MemberAssign : ExprKind::CompoundMemberAssign;
        e->line = c->getStart()->getLine();
        e->op = op;
        e->viaPointer = true;
        e->name = c->name->getText();
        e->lhs = buildCondExpr(c->base);
        if (c->idx) e->memberIndex = buildExpr(c->idx);
        e->rhs = buildExpr(c->val);
        return e;
    }
    if (auto *c = dynamic_cast<CParser::ExprCondContext *>(ctx)) {
        return buildCondExpr(c->condExpr());
    }
    err(ctx, "internal: unhandled expr alternative");
}

// Builds the common CompoundAssign(DerefAssign) shape for '++'/'--';
// caller sets kind/name/lhs and whether yieldOld (postfix only).
ExprPtr makeIncDec(antlr4::ParserRuleContext *ctx, const std::string &opToken, bool yieldOld) {
    auto one = std::make_unique<Expr>();
    one->kind = ExprKind::IntLit;
    one->line = ctx->getStart()->getLine();
    one->intValue = 1;
    auto e = std::make_unique<Expr>();
    e->line = ctx->getStart()->getLine();
    e->op = (opToken == "++") ? "+" : "-";
    e->yieldOld = yieldOld;
    e->rhs = std::move(one);
    return e;
}

// Wraps more than one declarator's Stmt into a single Block (already how
// IRBuilder executes a sequence of statements in order) so every caller of
// buildSimpleStmt - the statement-wrapper alt, and the for-loop's own
// init/post, both of which hold exactly one StmtPtr - keeps working
// unchanged; a lone declarator is returned as-is, matching pre-comma-list
// behavior exactly.
StmtPtr wrapDeclGroup(std::vector<StmtPtr> stmts, int line) {
    if (stmts.size() == 1) return std::move(stmts[0]);
    auto block = std::make_unique<Stmt>();
    block->kind = StmtKind::Block;
    block->isDeclGroup = true;
    block->line = line;
    block->body = std::move(stmts);
    return block;
}

StmtPtr buildSimpleStmt(CParser::SimpleStmtContext *ctx) {
    if (auto *c = dynamic_cast<CParser::LocalDeclGroupContext *>(ctx)) {
        Type baseType = buildType(c->typeSpec());
        bool isConst = c->cst != nullptr;
        bool isRegister = c->reg != nullptr;
        bool isVolatile = c->vol != nullptr;
        std::vector<StmtPtr> stmts;
        for (auto *d : c->decl) {
            if (auto *arr = dynamic_cast<CParser::LocalArrayDeclaratorContext *>(d)) {
                auto s = std::make_unique<Stmt>();
                s->kind = StmtKind::LocalDecl;
                s->line = arr->getStart()->getLine();
                s->declName = arr->IDENT()->getText();
                s->type = baseType;
                std::tie(s->arrayDims, s->arraySize) = parseArrayDims(arr->dims, arr, "an array size");
                s->arrayInit = buildArrayInit(arr->arrayInit());
                padArrayInit(s->arrayInit, s->arraySize, arr);
                s->isConst = isConst;
                s->isRegister = isRegister;
                s->isVolatile = isVolatile;
                stmts.push_back(std::move(s));
            } else if (auto *sc = dynamic_cast<CParser::LocalScalarDeclaratorContext *>(d)) {
                auto s = std::make_unique<Stmt>();
                s->kind = StmtKind::LocalDecl;
                s->line = sc->getStart()->getLine();
                s->declName = sc->IDENT()->getText();
                s->type = baseType;
                if (auto *e = sc->expr()) s->initOrReturnOrExpr = buildExpr(e);
                s->isConst = isConst;
                s->isRegister = isRegister;
                s->isVolatile = isVolatile;
                if (s->isConst && !s->initOrReturnOrExpr) {
                    err(sc, "a 'const' local must have an initializer");
                }
                stmts.push_back(std::move(s));
            } else {
                err(d, "internal: unhandled localDeclarator alternative");
            }
        }
        return wrapDeclGroup(std::move(stmts), c->getStart()->getLine());
    }
    if (auto *c = dynamic_cast<CParser::StaticLocalDeclGroupContext *>(ctx)) {
        Type baseType = buildType(c->typeSpec());
        bool isConst = c->cst != nullptr;
        bool isVolatile = c->vol != nullptr;
        std::vector<StmtPtr> stmts;
        for (auto *d : c->decl) {
            if (auto *arr = dynamic_cast<CParser::StaticLocalArrayDeclaratorContext *>(d)) {
                auto s = std::make_unique<Stmt>();
                s->kind = StmtKind::LocalDecl;
                s->isStatic = true;
                s->line = arr->getStart()->getLine();
                s->declName = arr->IDENT()->getText();
                s->type = baseType;
                std::tie(s->arrayDims, s->arraySize) = parseArrayDims(arr->dims, arr, "an array size");
                s->arrayInit = buildArrayInit(arr->arrayInit());
                padArrayInit(s->arrayInit, s->arraySize, arr);
                s->isConst = isConst;
                s->isVolatile = isVolatile;
                stmts.push_back(std::move(s));
            } else if (auto *sc = dynamic_cast<CParser::StaticLocalScalarDeclaratorContext *>(d)) {
                auto s = std::make_unique<Stmt>();
                s->kind = StmtKind::LocalDecl;
                s->isStatic = true;
                s->line = sc->getStart()->getLine();
                s->declName = sc->IDENT(0)->getText();
                s->type = baseType;
                s->isConst = isConst;
                s->isVolatile = isVolatile;
                if (sc->val || sc->identVal) {
                    ConstInit init = resolveConstOrEnumInit(sc->val, sc->sign, sc->identVal, sc, "a static local initializer");
                    auto lit = std::make_unique<Expr>();
                    lit->line = sc->getStart()->getLine();
                    if (init.isFloat) {
                        lit->kind = ExprKind::FloatLit;
                        lit->floatValue = init.floatValue;
                        lit->type = init.floatType;
                    } else {
                        lit->kind = ExprKind::IntLit;
                        lit->intValue = init.intValue;
                    }
                    s->initOrReturnOrExpr = std::move(lit);
                } else if (s->isConst) {
                    err(sc, "a 'const' local must have an initializer");
                }
                stmts.push_back(std::move(s));
            } else {
                err(d, "internal: unhandled staticLocalDeclarator alternative");
            }
        }
        return wrapDeclGroup(std::move(stmts), c->getStart()->getLine());
    }
    if (auto *c = dynamic_cast<CParser::FuncPtrLocalDeclStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::LocalDecl;
        s->line = c->getStart()->getLine();
        s->declName = c->IDENT()->getText();
        s->type = buildFuncPtrType(c->returnTypeSpec(), c->funcPtrParamTypeList());
        if (auto *e = c->expr()) s->initOrReturnOrExpr = buildExpr(e);
        s->isConst = c->cst != nullptr;
        s->isRegister = c->reg != nullptr;
        s->isVolatile = c->vol != nullptr;
        if (s->isConst && !s->initOrReturnOrExpr) {
            err(c, "a 'const' local must have an initializer");
        }
        return s;
    }
    if (auto *c = dynamic_cast<CParser::ExprStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::ExprStmt;
        s->line = c->getStart()->getLine();
        s->initOrReturnOrExpr = buildExpr(c->expr());
        return s;
    }
    err(ctx, "internal: unhandled simpleStmt alternative");
}

StmtPtr buildBlock(CParser::BlockContext *ctx) {
    auto s = std::make_unique<Stmt>();
    s->kind = StmtKind::Block;
    s->line = ctx->getStart()->getLine();
    for (auto *st : ctx->statement()) s->body.push_back(buildStmt(st));
    return s;
}

StmtPtr buildStmt(CParser::StatementContext *ctx) {
    if (auto *c = dynamic_cast<CParser::BlockStmtContext *>(ctx)) return buildBlock(c->block());

    if (auto *c = dynamic_cast<CParser::IfStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::If;
        s->line = c->getStart()->getLine();
        s->cond = buildExpr(c->expr());
        s->thenStmt = buildStmt(c->thenS);
        if (c->elseS) s->elseStmt = buildStmt(c->elseS);
        return s;
    }

    if (auto *c = dynamic_cast<CParser::WhileStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::While;
        s->line = c->getStart()->getLine();
        s->cond = buildExpr(c->expr());
        s->loopBody = buildStmt(c->statement());
        return s;
    }

    if (auto *c = dynamic_cast<CParser::ForStmtContext *>(ctx)) {
        int line = c->getStart()->getLine();

        // Desugars to { init; while (cond) body; }; see AST.h's Stmt::postStmt
        // for why post is kept separate from the loop body.
        StmtPtr init = c->init ? buildSimpleStmt(c->init) : nullptr;
        ExprPtr cond = c->cond ? buildExpr(c->cond) : nullptr;
        StmtPtr post = c->post ? buildSimpleStmt(c->post) : nullptr;
        StmtPtr body = buildStmt(c->statement());

        auto whileStmt = std::make_unique<Stmt>();
        whileStmt->kind = StmtKind::While;
        whileStmt->line = line;
        if (cond) {
            whileStmt->cond = std::move(cond);
        } else {
            whileStmt->cond = std::make_unique<Expr>();
            whileStmt->cond->kind = ExprKind::IntLit;
            whileStmt->cond->intValue = 1;
        }
        whileStmt->loopBody = std::move(body);
        whileStmt->postStmt = std::move(post);

        auto outer = std::make_unique<Stmt>();
        outer->kind = StmtKind::Block;
        outer->line = line;
        if (init) outer->body.push_back(std::move(init));
        outer->body.push_back(std::move(whileStmt));
        return outer;
    }

    if (auto *c = dynamic_cast<CParser::SwitchStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Switch;
        s->line = c->getStart()->getLine();
        s->cond = buildExpr(c->expr());

        bool sawDefault = false;
        std::vector<long> seenValues;
        for (auto *sc : c->switchCase()) {
            SwitchCase sw;
            if (auto *caseLabel = dynamic_cast<CParser::CaseLabelContext *>(sc)) {
                sw.value = resolveConstOrEnum(caseLabel->val, caseLabel->sign, caseLabel->identVal, caseLabel,
                                               "a case label");
                if (std::find(seenValues.begin(), seenValues.end(), sw.value) != seenValues.end()) {
                    err(caseLabel, "duplicate case value " + std::to_string(sw.value));
                }
                seenValues.push_back(sw.value);
                for (auto *st : caseLabel->statement()) sw.body.push_back(buildStmt(st));
            } else if (auto *defaultLabel = dynamic_cast<CParser::DefaultLabelContext *>(sc)) {
                if (sawDefault) err(defaultLabel, "switch statement has more than one 'default' label");
                sawDefault = true;
                sw.isDefault = true;
                for (auto *st : defaultLabel->statement()) sw.body.push_back(buildStmt(st));
            } else {
                err(sc, "internal: unhandled switchCase alternative");
            }
            s->cases.push_back(std::move(sw));
        }
        return s;
    }

    if (auto *c = dynamic_cast<CParser::ReturnStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Return;
        s->line = c->getStart()->getLine();
        if (auto *e = c->expr()) s->initOrReturnOrExpr = buildExpr(e);
        return s;
    }

    if (auto *c = dynamic_cast<CParser::BreakStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Break;
        s->line = c->getStart()->getLine();
        return s;
    }

    if (auto *c = dynamic_cast<CParser::ContinueStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Continue;
        s->line = c->getStart()->getLine();
        return s;
    }

    if (auto *c = dynamic_cast<CParser::GotoStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Goto;
        s->line = c->getStart()->getLine();
        s->declName = c->IDENT()->getText();
        return s;
    }

    if (auto *c = dynamic_cast<CParser::LabelStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Label;
        s->line = c->getStart()->getLine();
        s->declName = c->IDENT()->getText();
        s->thenStmt = buildStmt(c->statement());
        return s;
    }

    if (auto *c = dynamic_cast<CParser::AsmStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Asm;
        s->line = c->getStart()->getLine();
        if (c->text) s->asmText = c->text->getText();
        checkAsmSyntax(s->asmText, c->text ? static_cast<int>(c->text->getLine()) : s->line);
        return s;
    }

    if (auto *c = dynamic_cast<CParser::SimpleStmtWrapperContext *>(ctx)) {
        return buildSimpleStmt(c->simpleStmt());
    }

    if (dynamic_cast<CParser::EmptyStmtContext *>(ctx)) {
        auto s = std::make_unique<Stmt>();
        s->kind = StmtKind::Empty;
        return s;
    }

    err(ctx, "internal: unhandled statement alternative");
}

// Shared by buildStructDecl/buildUnionDecl below: structDeclContext and
// unionDeclContext (StructDeclContext/UnionDeclContext) are distinct
// generated ANTLR types but carry the exact same accessors (IDENT(0),
// packedTag, structMember() - unionDecl reuses structMember itself, see
// grammar/c/CParser.g4's own comment on it), so one templated body covers
// both rather than duplicating this member-list loop.
template <typename StructOrUnionDeclContext>
StructDecl buildAggregateDecl(StructOrUnionDeclContext *ctx, bool isUnion) {
    StructDecl decl;
    decl.tag = ctx->IDENT(0)->getText();
    decl.line = ctx->getStart()->getLine();
    decl.isUnion = isUnion;
    if (ctx->packedTag) {
        if (ctx->packedTag->getText() != "packed") {
            err(ctx, "unknown " + std::string(isUnion ? "union" : "struct") + " attribute '@" +
                          ctx->packedTag->getText() + "' - only '@packed' is supported");
        }
        decl.packed = true;
    }
    for (auto *m : ctx->structMember()) {
        StructMemberDecl member;
        member.name = m->IDENT()->getText();
        member.line = m->getStart()->getLine();
        if (m->returnTypeSpec()) {
            member.type = buildFuncPtrType(m->returnTypeSpec(), m->funcPtrParamTypeList());
        } else {
            member.type = buildType(m->typeSpec());
            if (m->size) {
                member.arraySize = static_cast<int>(parsePlainNumber(m->size, m, "a struct member's array size"));
                if (member.arraySize <= 0) err(m, "array size must be a positive integer");
            }
        }
        decl.members.push_back(std::move(member));
    }
    return decl;
}

StructDecl buildStructDecl(CParser::StructDeclContext *ctx) { return buildAggregateDecl(ctx, false); }

StructDecl buildUnionDecl(CParser::UnionDeclContext *ctx) { return buildAggregateDecl(ctx, true); }

// Registers an enum's tag and every member's value into g_enumTags/
// g_enumConstants (see their own comment above) - it has no AST node of
// its own to return, since nothing downstream of BuildAst ever needs to
// know an enum existed.
void buildEnumDecl(CParser::EnumDeclContext *ctx) {
    const std::string &tag = ctx->IDENT()->getText();
    if (g_enumTags.count(tag)) err(ctx, "redefinition of 'enum " + tag + "'");
    long next = 0;
    for (auto *m : ctx->enumMember()) {
        const std::string &name = m->IDENT()->getText();
        if (g_enumConstants.count(name)) err(m, "redefinition of enum constant '" + name + "'");
        long value = next;
        if (m->val) {
            value = parsePlainNumber(m->val, m, "an enum member's value");
            if (m->sign) value = -value;
        }
        g_enumConstants[name] = value;
        next = value + 1;
    }
    g_enumTags.insert(tag);
}

}  // namespace

Program buildProgram(CParser::ProgramContext *ctx) {
    Program prog;
    g_enumConstants.clear();
    g_enumTags.clear();
    for (auto *top : ctx->topLevelDecl()) {
        if (auto *sd = top->structDecl()) {
            prog.structs.push_back(buildStructDecl(sd));
        } else if (auto *ud = top->unionDecl()) {
            prog.structs.push_back(buildUnionDecl(ud));
        } else if (auto *ed = top->enumDecl()) {
            buildEnumDecl(ed);
        } else if (auto *fd = top->functionDecl()) {
            if (auto *ext = dynamic_cast<CParser::ExternFunctionDeclContext *>(fd)) {
                FunctionDecl fn;
                fn.name = ext->IDENT(0)->getText();
                fn.line = ext->getStart()->getLine();
                buildReturnType(ext->returnTypeSpec(), fn.returnType, fn.isVoid);
                if (auto *pl = ext->paramList()) {
                    for (auto *p : pl->param()) {
                        fn.params.push_back(buildParam(p));
                    }
                }
                if (ext->tag) {
                    std::string tagText = ext->tag->getText();
                    if (tagText != "nonrecursive" && tagText != "inline_args") {
                        err(ext, "unknown function attribute '@" + tagText +
                                      "' - the ones recognized are '@nonrecursive' and '@inline_args'");
                    }
                    fn.isNonRecursive = true;
                    if (tagText == "inline_args") fn.isInlineArgsEligible = true;
                }
                fn.isExternDecl = true;
                prog.functions.push_back(std::move(fn));
                continue;
            }
            auto *local = dynamic_cast<CParser::LocalFunctionDeclContext *>(fd);

            FunctionDecl fn;
            fn.name = local->IDENT(0)->getText();
            fn.line = local->getStart()->getLine();
            fn.isStatic = local->stat != nullptr;
            buildReturnType(local->returnTypeSpec(), fn.returnType, fn.isVoid);
            if (auto *pl = local->paramList()) {
                for (auto *p : pl->param()) {
                    fn.params.push_back(buildParam(p));
                }
            }
            if (local->tag) {
                std::string tagText = local->tag->getText();
                if (tagText != "nonrecursive" && tagText != "inline_args") {
                    err(local, "unknown function attribute '@" + tagText +
                                    "' - the ones recognized are '@nonrecursive' and '@inline_args'");
                }
                fn.isNonRecursive = true;
                if (tagText == "inline_args") fn.isInlineArgsEligible = true;
            }
            if (!local->block()) {
                // A bodyless declaration: IRBuilder uses its signature when no file in this compile
                // defines the function. A `static` one always has its definition in this file.
                if (!fn.isStatic) {
                    fn.isPrototype = true;
                    prog.functions.push_back(std::move(fn));
                }
                continue;
            }
            if (local->addr) {
                fn.hasAddress = true;
                fn.address = parsePlainNumber(local->addr, local, "a '@' address");
            }
            fn.body = buildBlock(local->block());
            prog.functions.push_back(std::move(fn));
        } else if (auto *gd = top->globalDecl()) {
            int line = gd->getStart()->getLine();
            if (auto *extGroup = dynamic_cast<CParser::ExternDeclGroupContext *>(gd)) {
                Type baseType = buildType(extGroup->typeSpec());
                bool isConst = extGroup->cst != nullptr;
                bool isVolatile = extGroup->vol != nullptr;
                for (auto *d : extGroup->decl) {
                    GlobalVar g;
                    g.line = line;
                    g.type = baseType;
                    g.isExternDecl = true;
                    g.isConst = isConst;
                    g.isVolatile = isVolatile;
                    if (auto *extArr = dynamic_cast<CParser::ExternArrayDeclaratorContext *>(d)) {
                        g.name = extArr->IDENT()->getText();
                        std::tie(g.arrayDims, g.arraySize) = parseArrayDims(extArr->dims, extArr, "an array size");
                    } else if (auto *extSc = dynamic_cast<CParser::ExternScalarDeclaratorContext *>(d)) {
                        g.name = extSc->IDENT()->getText();
                    } else {
                        err(d, "internal: unhandled externDeclarator alternative");
                    }
                    prog.globals.push_back(std::move(g));
                }
            } else if (auto *group = dynamic_cast<CParser::GlobalDeclGroupContext *>(gd)) {
                Type baseType = buildType(group->typeSpec());
                bool isStatic = group->stat != nullptr;
                bool isConst = group->cst != nullptr;
                bool isVolatile = group->vol != nullptr;
                for (auto *d : group->decl) {
                    GlobalVar g;
                    g.line = line;
                    g.type = baseType;
                    g.isStatic = isStatic;
                    g.isConst = isConst;
                    g.isVolatile = isVolatile;
                    if (auto *arr = dynamic_cast<CParser::GlobalArrayDeclaratorContext *>(d)) {
                        g.name = arr->IDENT()->getText();
                        std::tie(g.arrayDims, g.arraySize) = parseArrayDims(arr->dims, arr, "an array size");
                        g.arrayInit = buildArrayInit(arr->arrayInit());
                        padArrayInit(g.arrayInit, g.arraySize, arr);
                        if (arr->addr) {
                            g.hasAddress = true;
                            g.address = parsePlainNumber(arr->addr, arr, "a '@' address");
                        }
                    } else if (auto *sc = dynamic_cast<CParser::GlobalScalarDeclaratorContext *>(d)) {
                        g.name = sc->IDENT(0)->getText();
                        if (sc->val || sc->identVal) {
                            ConstInit init = resolveConstOrEnumInit(sc->val, sc->sign, sc->identVal, sc, "a global initializer");
                            g.hasInit = true;
                            g.hasFloatInit = init.isFloat;
                            if (init.isFloat) {
                                g.floatInitValue = init.floatValue;
                            } else {
                                g.initValue = init.intValue;
                            }
                        }
                        if (g.isConst && !g.hasInit) {
                            err(sc, "a 'const' global must have an initializer");
                        }
                        if (sc->addr) {
                            g.hasAddress = true;
                            g.address = parsePlainNumber(sc->addr, sc, "a '@' address");
                        }
                    } else {
                        err(d, "internal: unhandled globalDeclarator alternative");
                    }
                    prog.globals.push_back(std::move(g));
                }
            }
        }
    }
    return prog;
}

}  // namespace rcc
