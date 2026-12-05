lexer grammar KLexer;

// ---------------------------------------------------------------------
// Lexer half of rcc's K grammar (see KParser.g4 for the parser half
// and ../../docs/k-language.md for what the language actually is).
// K's only types are int8/int16/int32/int64 plus void - no char/
// string literals, no floats - so this lexer is a small subset of
// CLexer.g4's own token set, plus 'class'/typeParams' punctuation
// ('<'/'>', already present for relational/shift operators) and
// 'this'.
// ---------------------------------------------------------------------

CLASS_KW   : 'class' ;
INT8_KW    : 'int8' ;
INT16_KW   : 'int16' ;
INT32_KW   : 'int32' ;
INT64_KW   : 'int64' ;
VOID_KW    : 'void' ;
IF_KW      : 'if' ;
ELSE_KW    : 'else' ;
RETURN_KW  : 'return' ;
SIZEOF_KW  : 'sizeof' ;
THIS_KW    : 'this' ;

LPAREN   : '(' ;
RPAREN   : ')' ;
LBRACK   : '[' ;
RBRACK   : ']' ;
LBRACE   : '{' ;
RBRACE   : '}' ;
SEMI     : ';' ;
COMMA    : ',' ;
DOT      : '.' ;
ASSIGN   : '=' ;
STAR     : '*' ;
MINUS    : '-' ;
BANG     : '!' ;
TILDE    : '~' ;
SLASH    : '/' ;
PERCENT  : '%' ;
PLUS     : '+' ;
LE       : '<=' ;
GE       : '>=' ;
LT       : '<' ;
GT       : '>' ;
EQ       : '==' ;
NE       : '!=' ;
ANDAND   : '&&' ;
OROR     : '||' ;
// Compound-assignment operators and '++'/'--'/'?'/':' - each lexed as
// its own maximal-munch token ahead of ASSIGN/PLUS/etc. being tried
// alone (same automatic longest-match rule that makes '<=' beat '<'),
// same approach ../c/CLexer.g4 takes.
PLUSEQ    : '+=' ;
MINUSEQ   : '-=' ;
STAREQ    : '*=' ;
SLASHEQ   : '/=' ;
PERCENTEQ : '%=' ;
INC       : '++' ;
DEC       : '--' ;
QUESTION  : '?' ;
COLON     : ':' ;

Identifier
    : [a-zA-Z_] [a-zA-Z_0-9]*
    ;

IntLiteral
    : '0' [xX] [0-9a-fA-F]+
    | [0-9]+
    ;

LineComment
    : '//' ~[\r\n]* -> skip
    ;

BlockComment
    : '/*' .*? '*/' -> skip
    ;

Whitespace
    : [ \t\r\n]+ -> skip
    ;
