parser grammar KParser;

options { tokenVocab = KLexer; }

// ---------------------------------------------------------------------
// Parser half of rcc's K grammar (see KLexer.g4 for the lexer half,
// and ../../docs/k-language.md for what the language actually is).
// Shaped directly from the language's own spec: a small, fully
// object-oriented C-family language with generics - nothing lives at
// top level besides a class (externalDecl), each with member data and
// methods ('this' inside a method, one-dimensional arrays, a static
// array initializer `T name[N] = [v0, v1, ...];`), if/else, return,
// foreach (the only loop - see foreachStmt), the usual expression
// operators with C precedence, and `asm { ... }`
// (same escape-hatch raw-text mechanism as ../c/CLexer.g4/CParser.g4's
// own - see ASM_BEGIN/ASM_MODE/ASM_TEXT/ASM_END in KLexer.g4). No
// preprocessor, typedef, struct/union/enum, char/string literals,
// inheritance, constructors, access specifiers, floats, function
// pointers, switch, or goto - see KFrontend.cpp (src/frontend/k/) for
// how classes/generics (which have no analog anywhere else in rcc)
// lower onto rcc::AST's structs/functions by monomorphizing every
// distinct instantiation the program actually uses, and for how the
// class named 'Application' and its 'main' method serve as the
// program's one entry point.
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
    ;

classDecl
    : 'class' Identifier typeParams? LBRACE classMember* RBRACE ';'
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
// an array declarator's is a literal element list (`[0, 1, 2]`), or
// the fill shorthand (`[0*]`, exactly one value followed by '*') for
// repeating one value across every element - see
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
    | '[' assignExpr '*' ']'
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
    : LBRACE blockItem* RBRACE
    ;

blockItem
    : declaration
    | statement
    ;

statement
    : block                                 # blockStatement
    | ifStmt                                 # ifStatement
    | foreachStmt                            # foreachStatement
    | 'return' expr? ';'                     # returnStatement
    | ASM_BEGIN text=ASM_TEXT? ASM_END       # asmStatement
    | expr? ';'                              # exprStatement
    ;

ifStmt
    : 'if' '(' expr ')' statement ('else' statement)?
    ;

// `foreach (T x : arr) BODY` - a counted loop over a real fixed-size
// array (not an array parameter, which carries no compile-time length -
// see KFrontend.cpp's VarInfo::arrayLen); desugars to a plain index-
// counted `while` the same way C's own `for` desugars in BuildAst.cpp.
foreachStmt
    : 'foreach' '(' type Identifier ':' Identifier ')' statement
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
