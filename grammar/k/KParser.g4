parser grammar KParser;

options { tokenVocab = KLexer; }

// ---------------------------------------------------------------------
// Parser half of rcc's K grammar (see KLexer.g4 for the lexer half,
// and ../../docs/k-language.md for what the language actually is).
// Shaped directly from the language's own spec: a small C-family,
// object-oriented language with generics - global/local variables,
// one-dimensional arrays, generic classes (member data and methods,
// 'this' inside methods), functions, if/else, return, and the usual
// expression operators with C precedence, plus a static array
// initializer (`T name[N] = [v0, v1, ...];`, exactly N compile-time-
// constant elements). No preprocessor, typedef, struct/union/enum,
// char/string literals, inheritance, constructors, access specifiers,
// floats, function pointers, switch, or goto - see KFrontend.cpp
// (src/frontend/k/) for how
// classes/generics (which have no analog anywhere else in rcc) lower
// onto rcc::AST's structs/functions by monomorphizing every distinct
// instantiation the program actually uses.
//
// Alternatives below carry '#' labels purely so KFrontend.cpp can
// dispatch on the generated Context subclasses via dynamic_cast,
// same convention CParser.g4/PascalParser.g4 each use - no change to
// the accepted language itself.
// ---------------------------------------------------------------------

program
    : externalDecl* EOF
    ;

externalDecl
    : classDecl
    | functionDef
    | declaration
    ;

classDecl
    : 'class' Identifier typeParams? '{' classMember* '}' ';'
    ;

typeParams
    : '<' Identifier (',' Identifier)* '>'
    ;

classMember
    : functionDef
    | declaration
    ;

declaration
    : type initDeclarator (',' initDeclarator)* ';'
    ;

initDeclarator
    : declarator ('=' initializer)?
    ;

// A scalar/class-typed declarator's initializer is a plain expression;
// an array declarator's is a literal element list (`[0, 1, 2]`) - see
// ../../docs/k-language.md's own "Static arrays" - every array's
// element count is already a compile-time constant (declarator's own
// IntLiteral size), so the element list is one too: KFrontend.cpp
// evaluates each element the same compile-time-constant way a plain
// scalar global's own initializer already is.
initializer
    : assignExpr
    | arrayInit
    ;

arrayInit
    : '[' assignExpr (',' assignExpr)* ']'
    ;

declarator
    : Identifier ('[' IntLiteral? ']')?
    ;

typeSpec
    : 'int8'
    | 'int16'
    | 'int32'
    | 'int64'
    ;

functionDef
    : returnType Identifier '(' paramList? ')' block
    ;

type
    : typeSpec                  # scalarType
    | Identifier typeArgs?      # namedType
    ;

typeArgs
    : '<' type (',' type)* '>'
    ;

returnType
    : type
    | 'void'
    ;

paramList
    : 'void'
    | param (',' param)*
    ;

param
    : type declarator
    ;

block
    : '{' blockItem* '}'
    ;

blockItem
    : declaration
    | statement
    ;

statement
    : block                 # blockStatement
    | ifStmt                 # ifStatement
    | 'return' expr? ';'     # returnStatement
    | expr? ';'              # exprStatement
    ;

ifStmt
    : 'if' '(' expr ')' statement ('else' statement)?
    ;

// --- Expressions: lowest to highest precedence; assignment is
// right-associative. ---------------------------------------------------

expr
    : assignExpr (',' assignExpr)*
    ;

assignExpr
    : unary assignOp assignExpr   # assign
    | ternary                      # plainTernary
    ;

assignOp
    : '=' | '+=' | '-=' | '*=' | '/=' | '%='
    ;

ternary
    : binary ('?' expr ':' ternary)?
    ;

// ANTLR4 resolves precedence by alternative order (earlier = tighter),
// same direct-left-recursion style ../c/CParser.g4's condExpr uses.
binary
    : binary op=('*' | '/' | '%') binary    # mulDivMod
    | binary op=('+' | '-') binary           # addSub
    | binary op=('<' | '>' | '<=' | '>=') binary  # relational
    | binary op=('==' | '!=') binary          # equality
    | binary op='&&' binary                   # logicalAnd
    | binary op='||' binary                   # logicalOr
    | unary                                    # unaryBinary
    ;

unary
    : op=('-' | '+' | '!' | '~' | '++' | '--') unary   # unaryOp
    | 'sizeof' '(' typeName ')'                          # sizeofTypeExpr
    | 'sizeof' unary                                     # sizeofExprExpr
    | '(' typeName ')' unary                             # castExpr
    | postfix                                             # postfixUnary
    ;

postfix
    : primary postfixOp*
    ;

postfixOp
    : '[' expr ']'          # indexOp
    | '.' Identifier         # memberOp
    | '(' argList? ')'       # callOp
    | '++'                   # postIncOp
    | '--'                   # postDecOp
    ;

argList
    : assignExpr (',' assignExpr)*
    ;

primary
    : 'this'        # thisExpr
    | Identifier     # identExpr
    | IntLiteral      # intLitExpr
    | '(' expr ')'    # parenExpr
    ;

typeName
    : typeSpec
    ;
