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
FOREACH_KW : 'foreach' ;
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

// `asm { ... }` is an escape hatch, not a parsed sub-language: the
// raw text between the braces (ASM_TEXT, captured verbatim here - no
// nested braces, since no target's own assembly dialect uses them) is
// emitted into the generated assembly exactly as written, with no
// attempt by rcc to understand it - see ../../docs/k-language.md's
// "Inline asm" (same mechanism ../c/CLexer.g4 uses for C's own
// `asm { }`).
ASM_BEGIN : 'asm' [ \t\r\n]* '{' -> pushMode(ASM_MODE) ;

mode ASM_MODE;
ASM_TEXT : ~[}]+ ;
ASM_END  : '}' -> popMode ;
