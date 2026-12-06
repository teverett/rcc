parser grammar CParser;

options { tokenVocab = CLexer; }

// ---------------------------------------------------------------------
// Parser half of rcc's C-subset grammar (see CLexer.g4 for
// the lexer half, and ../README.md for exactly what's in and out of
// scope: char/short/int/long/long long, each signed or unsigned, each
// optionally pointer-typed (typeSpec's own trailing '*'s - see
// ../src/Type.h's Type::ptrDepth), plus void* (pointer-typed only - a
// bare 'void' stays return-type-only, via returnTypeSpec), a
// function-pointer declarator (see structMember's own comment below),
// and a narrower form of `struct`/`union`
// and `enum` (see ../docs/language.md's own "Structs"/"Unions"/"Enums"
// sections) - no typedefs; float/double are supported (neither signed nor
// unsigned). An array's initializer is
// always a literal list, never a general expression). This is a
// from-scratch grammar sized for that
// subset, not a full ISO C grammar - the same approach ../../pdp-assembler
// takes for as.s with grammar/Pdp7.g4. Keyword/punctuation literals (`'if'`,
// `'('`, ...) are written directly here rather than named in
// CLexer.g4 - ANTLR resolves them against the shared token vocabulary
// automatically; CLexer.g4 only names tokens that need real lexer
// logic (IDENT/NUMBER/CHARLIT/the `asm` block's own mode).
// ---------------------------------------------------------------------

program
    : topLevelDecl* EOF
    ;

// A declared type - every 'int' this grammar used to hardcode (in a
// function/param/global/local declaration, or a cast/sizeof's
// parenthesized operand) is one of these now. A trailing run of '*'s
// (zero or more) makes it a pointer - 'int*' one level, 'int**' two,
// etc; see ../src/Type.h's own Type::ptrDepth. No ambiguity with
// mulExpr/parenExpr: baseTypeSpec always starts with one of
// char/short/int/long/signed/unsigned/float/double, none of which can
// start an expr, so ANTLR tells a cast/sizeof's parenthesized type apart from a
// parenthesized expression by that first token alone, same as before
// this rule grew its own trailing '*'s.
// 'void' is only ever a pointer base here (`void*`, `void**`, ...), never
// bare - a bare 'void' type is still only reachable through
// returnTypeSpec below, so this alternative's trailing '*'+ (at least
// one, unlike baseTypeSpec's own '*'*) is what keeps the two from
// overlapping; BuildAst.cpp's buildType tells the two typeSpec
// alternatives apart by whether baseTypeSpec() is null.
typeSpec
    : baseTypeSpec '*'*
    | 'void' '*'+
    ;

// BuildAst turns this into a rcc::Type (see ../src/Type.h); a bare
// 'signed'/'unsigned' with no following width keyword means int, same
// as real C.
baseTypeSpec
    : ('signed' | 'unsigned')? 'char'                        # charType
    | ('signed' | 'unsigned')? 'short' 'int'?                 # shortType
    | ('signed' | 'unsigned')? 'int'                          # intType
    | ('signed' | 'unsigned')? 'long' 'long' 'int'?           # longLongType
    | ('signed' | 'unsigned')? 'long' 'int'?                  # longType
    | ('signed' | 'unsigned')                                  # signedOrUnsignedType
    | 'float'                                                  # floatType
    | 'double'                                                 # doubleType
    // 'struct' is a fixed keyword, so this introduces no lookup-based
    // "is this identifier a type name" ambiguity - same disambiguation
    // invariant the other alternatives above already rely on.
    | 'struct' IDENT                                          # structType
    // 'union' is likewise a fixed keyword, and likewise introduces no
    // ambiguity - see unionDecl below for its own definition, which
    // shares structMember for its own member list (nothing in that rule
    // is struct-specific).
    | 'union' IDENT                                           # unionType
    // 'enum' is likewise a fixed keyword. Unlike struct, an enum has no
    // runtime type of its own at all once resolved - BuildAst.cpp's
    // buildBaseType turns this straight into plain 'int' (after checking
    // the tag is actually defined - see enumDecl below), so Type.h never
    // needs to know enums exist.
    | 'enum' IDENT                                            # enumType
    ;

topLevelDecl
    : functionDecl
    | globalDecl
    | structDecl
    | unionDecl
    | enumDecl
    ;

// No standalone forward-declaration statement ('struct Foo;') - a tag
// only ever comes from a full definition (tag + member list), matching
// this subset's general define-before-use approach elsewhere (e.g.
// functionDecl's own same-file forward declaration is explicit, not
// implicit). IRBuilder.cpp's own registerStructs()/resolveMemberStructType()
// still require a by-value member's tag to already be fully defined
// (its own offset depends on that struct's real size), but a pointer
// member is exempt - it may name its own struct's tag (self-reference)
// or another tag defined later in the file (forward reference), since a
// pointer never needs its pointee's layout. A struct and a union share
// one tag namespace, same as real C (`struct Foo {...};
// union Foo {...};` is a redefinition, not two independent tags - see
// BuildAst.cpp's buildAggregateDecl).
// An optional '@packed' disables inter-member padding and forces
// alignment to 1 - see StructLayout.cpp's own packed branch for what
// this changes and docs/language.md's "Structs" section for the
// exact surface (all-or-nothing byte packing, no per-member control).
// The word after '@' is a plain IDENT, not a reserved keyword, so
// 'packed' stays usable as an ordinary identifier everywhere else
// (e.g. a variable named `packed`) - BuildAst.cpp's buildAggregateDecl
// checks its text is exactly "packed" and rejects anything else.
structDecl
    : 'struct' IDENT ('@' packedTag=IDENT)? LBRACE structMember+ RBRACE ';'
    ;

// Every member overlaps the same storage (byte offset 0), sized to the
// widest one - see StructLayout.cpp's own computeUnionLayout() - rather
// than structDecl's own sequential layout; otherwise the exact same
// shape (and the exact same structMember rule, unchanged, for its own
// member list - see docs/language.md's "Unions" section for what's
// deliberately not supported yet: anonymous unions, and a union as a
// function parameter/return type by value).
unionDecl
    : 'union' IDENT ('@' packedTag=IDENT)? LBRACE structMember+ RBRACE ';'
    ;

// The second alternative is a function-pointer member (`int (*cb)(int);`)
// - its declared type is the pointee returnTypeSpec one level further
// pointered (see buildFuncPtrType), with funcPtrParamTypeList accepted and
// checked but, like a plain computed function pointer's own call site
// (`IR.h`'s `ExprKind::CallPtr`), not otherwise retained.
structMember
    : typeSpec IDENT ('[' size=NUMBER ']')? ';'
    | returnTypeSpec '(' '*' IDENT ')' '(' funcPtrParamTypeList? ')' ';'
    ;

// The parameter TYPE list inside a function-pointer declarator's own
// parens - just types, no names (nothing ever names them individually,
// since the pointer's own declared signature isn't retained - see
// structMember's comment above). A lone 'void' spells "no parameters",
// same meaning as paramList's own 'void' alternative.
funcPtrParamTypeList
    : typeSpec (',' typeSpec)*
    | 'void'
    ;

// Like struct, no forward declaration - a tag must be fully defined,
// textually, before any use of it or of its members (see
// BuildAst.cpp's buildEnumDecl). A member with no '=' takes the
// previous member's value plus one (0 for the first member), same as
// real C; a member that gives one may reuse an already-assigned value
// (also same as real C), but may not reuse an already-declared
// member's own NAME.
enumDecl
    : 'enum' IDENT LBRACE enumMember (',' enumMember)* ','? RBRACE ';'
    ;

enumMember
    : IDENT ('=' sign='-'? val=NUMBER)?
    ;

// A trailing ';' instead of a block, with no leading 'extern', is a
// same-file forward declaration: allowed so a function can be
// declared before its real definition textually, but it emits
// nothing and has no effect on resolution - BuildAst discards it
// outright (see BuildAst.cpp's buildProgram); every function in this
// file is already registered by name, regardless of textual order,
// before any body is built. An 'extern' declaration (always
// bodyless) is different: it's the only way to tell IRBuilder a
// name used only via '&'/an array-initializer element in this file
// (never called, so resolveFunc's own call-site fallback never
// fires) is a FUNCTION defined in another file, not data - see
// IRBuilder.cpp's own header comment on why this is needed at all now
// (neither direction can be silently guessed any more).
//
// An optional '@' addr pins the function's entry point to an exact
// address - see ../docs/ir.md's "Fixed absolute placement" and
// ../docs/language.md's "Placement" section for what that
// address means on each backend, and the real motivation (kernel
// interrupt/trap vectors). Not meaningful on an 'extern' declaration
// (that address lives in whichever file really defines it), so not
// offered on that alternative.
//
// An 'extern' declaration CAN carry its own '@nonrecursive' tag,
// unlike '@' addr above: it's a claim about the callee's own
// reentrancy, needed by the CALLER's own codegen (the fast calling
// convention a nonrecursive callee's static parameter cells make
// possible - see docs/language.md's "Non-recursion" section's own
// cross-file contract) even when the real definition, and whatever
// it's really tagged with, live in a file this compilation never
// sees. BuildAst.cpp doesn't (can't) check this claim against the
// real definition when they're in different files - same trust-based
// contract '@nonrecursive' itself already is cross-file for
// reentrancy; getting it wrong here is this same contract's
// consequence, not a new kind of risk.
//
// 'static' gives this function internal linkage: it's still a normal
// function in this file, but never becomes an extern placeholder another
// file's 'extern' declaration can resolve against - see docs/language.md's
// "Static declarations" section.
//
// An optional '@' tag (currently only '@nonrecursive' is recognized) comes
// before the '@' addr placement, same as structDecl's own '@packedTag' -
// see docs/language.md's "Non-recursion" section for what it asserts and
// BuildAst.cpp's own check of its text (a plain IDENT, not a reserved
// keyword, so 'nonrecursive' stays usable as an ordinary identifier
// everywhere else).
// 'const' before the return type is accepted the same way param's own
// 'register' is - see param's comment below - and unenforced: Type has
// no qualifier concept to apply it to, so it's purely a parse-level
// accommodation for callers who write it out of habit (e.g. a getter
// like `static const char * state_name(...)`).
functionDecl
    : 'extern' cst='const'? returnTypeSpec IDENT '(' paramList? ')' ('@' tag=IDENT)? ';'                   # externFunctionDecl
    | stat='static'? cst='const'? returnTypeSpec IDENT '(' paramList? ')' ('@' tag=IDENT)? ('@' addr=NUMBER)? (block | ';') # localFunctionDecl
    ;

// A function's return type is either an ordinary typeSpec or 'void'
// ("no value") - 'void' is deliberately not a baseTypeSpec alternative,
// so it can never appear anywhere else typeSpec is used (a variable/
// param/cast/sizeof operand), only here.
returnTypeSpec
    : typeSpec
    | 'void'
    ;

// A lone 'void' spells "no parameters" the standard ISO C way, same
// meaning as an empty paramList (functionDecl's own `paramList?`) -
// BuildAst.cpp needs no special case since this alternative's
// param() collection is simply empty, same as omitting paramList
// entirely.
paramList
    : param (',' param)*
    | 'void'
    ;

// 'const' marks the declared name itself as never written to after its
// declaration - see ../docs/language.md's "Const declarations" section
// for exactly what it does (and doesn't, e.g. no pointee-vs-pointer
// distinction) protect. 'register' is an optional hint accepted for real
// C's sake - see ../docs/language.md's "Register declarations" section;
// this subset doesn't act on it, same as real C compilers are free not to.
// 'volatile' marks every read/write of the declared name itself as a real
// access the optimizer must neither drop, reorder past another volatile
// access, nor assume equal to an earlier or later one - see
// ../docs/language.md's "Volatile declarations" section.
// The second alternative is a function-pointer parameter (`int (*cb)(int)`)
// - see structMember's own comment above for what its declared type ends
// up being and why its param-type list isn't retained.
param
    : reg='register'? cst='const'? vol='volatile'? typeSpec IDENT
    | reg='register'? cst='const'? vol='volatile'? returnTypeSpec '(' '*' IDENT ')' '(' funcPtrParamTypeList? ')'
    ;

// The optional '@' addr on each local alternative is the same fixed-
// address placement functionDecl takes - see its comment above. An
// 'extern' global declaration (always no initializer, no '@') is the
// data-side counterpart of an 'extern' function declaration above:
// the only way to tell IRBuilder a name used only via '&'/an array-
// initializer element in this file is DATA defined in another file,
// not a function.
//
// 'static' on a non-'extern' global gives it internal linkage, same as on
// a function above. 'const' (on any alternative here, including 'extern')
// marks the global as never written to after its declaration - see param's
// own comment above and ../docs/language.md's "Const declarations" section.
// 'volatile' (likewise on any alternative here) is the same real-access
// guarantee as param's own - see param's comment above.
// Each alternative admits a comma-separated list of declarators sharing
// one base type/storage class (`int a, b[4];`), same as real C - every
// declarator still picks its own array-vs-scalar shape, initializer and
// '@' address independently (see globalDeclarator/externDeclarator below).
globalDecl
    : 'extern' cst='const'? vol='volatile'? typeSpec decl+=externDeclarator (',' decl+=externDeclarator)* ';'  # externDeclGroup
    | stat='static'? cst='const'? vol='volatile'? typeSpec decl+=globalDeclarator (',' decl+=globalDeclarator)* ';'  # globalDeclGroup
    ;

externDeclarator
    : IDENT ('[' dims+=NUMBER ']')+   # externArrayDeclarator
    | IDENT                       # externScalarDeclarator
    ;

globalDeclarator
    : IDENT ('[' dims+=NUMBER ']')+ ('=' arrayInit)? ('@' addr=NUMBER)?    # globalArrayDeclarator
    // The initializer is a plain (optionally negated) literal, or an
    // already-declared enum constant's bare name (identVal) - see
    // BuildAst.cpp's resolveConstOrEnum.
    | IDENT ('=' (sign='-'? val=(NUMBER | FLOAT_NUMBER) | identVal=IDENT))? ('@' addr=NUMBER)?  # globalScalarDeclarator
    ;

// Elements are plain literals, optionally negated, or a bare function/
// global name standing for that symbol's own address (the dispatch-
// table idiom a jump table like unix v6/v7's s1.s .sysloc/locsw/locn
// needs: an array of code/data addresses, not values). Resolving a
// symbol element to its real linked address
// is BuildAst/IRBuilder/the linker's job, same as '&' elsewhere in
// this grammar (condExpr's addrOfExpr) and functionDecl's/
// globalDecl's own '@' addr - this rule only admits the syntax.
arrayInit
    : LBRACE elem+=arrayInitElem (',' elem+=arrayInitElem)* RBRACE
    ;

arrayInitElem
    : sign='-'? (NUMBER | FLOAT_NUMBER)   # numArrayElem
    | IDENT    # symArrayElem
    ;

block
    : LBRACE statement* RBRACE
    ;

statement
    : block                                                       # blockStmt
    | 'if' '(' expr ')' thenS=statement ('else' elseS=statement)? # ifStmt
    | 'while' '(' expr ')' statement                              # whileStmt
    | 'for' '(' init=simpleStmt? ';' cond=expr? ';' post=simpleStmt? ')' statement # forStmt
    | 'switch' '(' expr ')' LBRACE switchCase* RBRACE             # switchStmt
    | 'return' expr? ';'                                          # returnStmt
    | 'break' ';'                                                 # breakStmt
    | 'continue' ';'                                              # continueStmt
    | 'goto' IDENT ';'                                            # gotoStmt
    // A label attaches to exactly the one statement that follows its
    // ':' (real C's own rule - the label isn't a block of its own),
    // so this recurses back into `statement`, letting `a: b: stmt;`
    // chain naturally. No ambiguity with assignExpr/exprStmt (also
    // IDENT-first): the very next token (':' vs '='/';'/etc) tells
    // them apart.
    | IDENT ':' statement                                         # labelStmt
    | ASM_BEGIN text=ASM_TEXT? ASM_END                             # asmStmt
    | simpleStmt ';'                                              # simpleStmtWrapper
    | ';'                                                         # emptyStmt
    ;

// A 'static' local's initializer is restricted to the same compile-time-
// constant form a global's is (plain, optionally negated, NUMBER) rather
// than a general expr - it's evaluated once, not on every call, so there's
// no runtime value available to initialize it from. 'const' on any
// alternative here marks the local as never written to after its
// declaration - see param's own comment above and
// ../docs/language.md's "Const declarations" section. 'register' (only on
// the two non-'static' alternatives - real C's own two storage-class
// specifiers are mutually exclusive) is the same accepted-but-unacted-on
// hint as param's - see param's own comment above.
// Each alternative admits a comma-separated list of declarators sharing
// one base type/storage class (`unsigned int row, col;`), same as real C -
// every declarator still picks its own array-vs-scalar shape and
// initializer independently (see localDeclarator/staticLocalDeclarator
// below).
// A function-pointer local (`int (*cb)(int) = &f;`) - see structMember's
// own comment above for what its declared type ends up being; unlike
// localDeclGroup/staticLocalDeclGroup it's always a single declarator,
// never a comma-shared-type list. 'volatile' (on every alternative here)
// is the same real-access guarantee as param's own - see param's comment
// above.
simpleStmt
    : reg='register'? cst='const'? vol='volatile'? typeSpec decl+=localDeclarator (',' decl+=localDeclarator)*                 # localDeclGroup
    | 'static' cst='const'? vol='volatile'? typeSpec decl+=staticLocalDeclarator (',' decl+=staticLocalDeclarator)*             # staticLocalDeclGroup
    | reg='register'? cst='const'? vol='volatile'? returnTypeSpec '(' '*' IDENT ')' '(' funcPtrParamTypeList? ')' ('=' expr)?   # funcPtrLocalDeclStmt
    | expr                                                                  # exprStmt
    ;

localDeclarator
    : IDENT ('[' dims+=NUMBER ']')+ ('=' arrayInit)?    # localArrayDeclarator
    | IDENT ('=' expr)?                              # localScalarDeclarator
    ;

// A 'static' local's initializer is restricted to the same compile-time-
// constant form a global's is (plain, optionally negated, NUMBER) rather
// than a general expr - see simpleStmt's own comment above.
staticLocalDeclarator
    : IDENT ('[' dims+=NUMBER ']')+ ('=' arrayInit)?                       # staticLocalArrayDeclarator
    | IDENT ('=' (sign='-'? val=NUMBER | identVal=IDENT))?              # staticLocalScalarDeclarator
    ;

// A case label's value is a plain (optionally negated) integer literal,
// not a general constant-expression - the same deliberately-minimal
// idiom arrayInitElem already uses for its own element literals (see
// arrayInitElem above). `statement*` (not a required `block`) is what
// gives case/default bodies real C fallthrough: nothing here stops
// control reaching the next switchCase's label, same as the labels
// themselves impose no scope of their own (BuildAst/IRBuilder treat the
// whole switch body as a single scope, like block's own statement*).
switchCase
    : 'case' (sign='-'? val=NUMBER | identVal=IDENT) ':' statement*   # caseLabel
    | 'default' ':' statement*                                       # defaultLabel
    ;

// op defaults to plain '=' (an ordinary assignment); any of the ten
// compound-assignment operators instead means "combine with the
// current value first" - see BuildAst.cpp's own handling of this
// token for exactly which AST node each one builds (a bare '=' keeps
// building today's plain Assign/DerefAssign, unchanged; a compound
// operator builds CompoundAssign/CompoundDerefAssign instead, so the
// target's own index/pointer sub-expression is only ever evaluated
// once - see ../docs/ir.md's own note on this).
assignOp
    : '=' | '+=' | '-=' | '*=' | '/=' | '%=' | '&=' | '^=' | '|=' | '<<=' | '>>='
    ;

expr
    : '*' ptr=condExpr op=assignOp val=expr         # assignDerefExpr
    // A parenthesized dereference as an assignment target - '(*(uint8_t *)addr) = val;' -
    // rather than the bare '*condExpr' shape above: the outer parens mean this doesn't
    // match assignDerefExpr at all (which requires the '*' to be the very first token),
    // even though the exact same expression with no outer parens already works, and so
    // does reading through the parenthesized form on the right-hand side of something else
    // (ordinary parenExpr/derefExpr, unaffected). BuildAst.cpp builds the identical
    // DerefAssign/CompoundDerefAssign node assignDerefExpr does, from `ptr`.
    | '(' '*' ptr=condExpr ')' op=assignOp val=expr   # assignParenDerefExpr
    | IDENT ('[' idx+=expr ']')+ op=assignOp val=expr   # assignIndexExpr
    // Indexing a parenthesized expression, as an assignment target - '((uint8_t *)addr)[i]
    // = val;' - the same parenthesized-base shape condExpr's own indexPtrExpr uses below,
    // for the same reason (no ambiguity with assignIndexExpr above, which stays IDENT-only).
    // BuildAst.cpp desugars this to real C's own '*(x+i) = val' (or, chained,
    // '*(*(x+i)+j) = val'), reusing DerefAssign/CompoundDerefAssign - there's no declared
    // array shape to combine multiple subscripts against here, only a computed pointer.
    | '(' ptr=expr ')' ('[' idx+=expr ']')+ op=assignOp val=expr   # assignIndexPtrExpr
    | IDENT op=assignOp val=expr                     # assignExpr
    // base.name = val / base.name[idx] = val (and '->' likewise). `base`
    // is a general condExpr (not just IDENT) so this also covers an
    // array-of-structs element (`pts[i].x = v`) and a chained member
    // (`a.b.c = v`) - see condExpr's own memberAccessExpr/
    // memberAccessPtrExpr alternatives below, which this mirrors for the
    // assignment-target position.
    | base=condExpr '.' name=IDENT ('[' idx=expr ']')? op=assignOp val=expr    # assignMemberExpr
    | base=condExpr '->' name=IDENT ('[' idx=expr ']')? op=assignOp val=expr  # assignMemberPtrExpr
    | condExpr                                        # exprCond
    ;

// Left-recursive precedence chain: the topmost alternative binds
// tightest (ANTLR4 convention - see the ANTLR4 reference's own
// expr-precedence example), down to '||' which binds loosest.
// Bitwise operators (added alongside the arithmetic/logical ones
// above) sit at the same relative spots real C puts them: shifts
// bind tighter than relational comparisons but looser than '+'/'-';
// '&'/'^'/'|' bind looser than equality but tighter than '&&' - see
// ../docs/language.md's "Bitwise operators" for what each one
// actually does on each backend (notably: pdp7 has no hardware `or`
// or variable-count shift, so `|` and `<<`/`>>` are synthesized from
// instructions it does have).
condExpr
    // Postfix '++'/'--': same three assignable-target shapes as
    // assignExpr/assignIndexExpr/assignDerefExpr above (BuildAst
    // enforces this - plain IDENT, IDENT[idx], or *condExpr - there's
    // no grammar rule for "any arbitrary assignable condExpr", same
    // reasoning as assignment's own three explicit shapes). Placed at
    // the same tightest tier as the primaries below, matching real C's
    // own postfix-expression precedence (binds tighter than the
    // prefix form a few lines down).
    : IDENT op=('++'|'--')                            # postIncDecVarExpr
    | IDENT ('[' idx+=expr ']')+ op=('++'|'--')           # postIncDecIndexExpr
    | '*' ptr=condExpr op=('++'|'--')                 # postIncDecDerefExpr
    | IDENT '(' argList? ')'                          # callExpr
    // Calling through a computed function address (e.g.
    // (table[i])(1, 2), (fp)()) rather than a literal function name -
    // the dispatch-table idiom's other half, alongside '&' on a
    // function name (addrOfExpr above). The callee is any
    // parenthesized expr, not just IDENT, same as parenExpr below -
    // ANTLR's lookahead tells the two apart by whether a '(' argList?
    // ')' follows the closing paren. Every argument passes through with
    // no conversion - there's no declared callee signature to convert
    // against until the callee is known, which for this alternative it
    // isn't, at compile time (same passthrough an unprototyped external
    // call's own arguments already get) - and only lowers to a real call
    // on a backend whose own TypeWidths::supportsCallPtrArgs is true; see
    // IRBuilder.cpp's own ExprKind::CallPtr case for the one that isn't.
    | '(' expr ')' '(' argList? ')'                   # callPtrExpr
    | IDENT ('[' idx+=expr ']')+                      # indexExpr
    // Indexing a parenthesized expression - '((uint8_t *)0x3C00)[i]' - rather than a bare
    // name (indexExpr above): the same "parenthesized base, not a general condExpr" shape
    // callPtrExpr just above uses for calling a computed callee, for the same reason (no
    // ambiguity with parenExpr below - ANTLR tells all three apart by whatever follows the
    // closing ')': '(' means callPtrExpr, '[' means this, anything else means parenExpr).
    // Chained brackets ('(x)[i][j]') desugar in BuildAst.cpp to repeated pointer-plus-offset
    // dereferences, not combined into one linear offset the way a real declared
    // multi-dimensional array's own indexExpr is - there's no declared array shape here to
    // combine against, only a computed pointer value, so this means exactly what real C's
    // own '*(*(x+i)+j)' does.
    | '(' ptr=expr ')' ('[' idx+=expr ']')+            # indexPtrExpr
    | IDENT                                           # varExpr
    | NUMBER                                          # numExpr
    | FLOAT_NUMBER                                    # floatNumExpr
    | CHARLIT                                         # charExpr
    | STRINGLIT                                       # stringLitExpr
    | '(' expr ')'                                    # parenExpr
    | 'sizeof' '(' typeSpec ')'                       # sizeofTypeExpr
    | 'sizeof' '(' expr ')'                           # sizeofExprExpr
    // base.name / base.name[idx] (and '->' likewise); '[idx]' only
    // applies when the member itself is an array, indexed in the same
    // step (`buf.data[2]`), not a general "index anything" form - plain
    // array indexing stays IDENT-only (indexExpr above), so there's no
    // overlap/ambiguity between the two. `base` being a full condExpr
    // (not just IDENT) means this alternative is naturally left-
    // recursive, which ANTLR4 only allows for a rule referencing itself
    // - condExpr, not the flatter primaries above - but it still has to
    // sit BEFORE derefExpr/addrOfExpr below, not after: '.'/'->' are
    // postfix operators in real C, binding tighter than prefix '*'/'&',
    // so `&from->ctx` has to parse as `&(from->ctx)`, not `(&from)->ctx`
    // - listing member access after deref/addrOf (as an earlier version
    // of this grammar did) parsed it the wrong way, rejecting
    // `&from->ctx`/`&p.field` outright once IRBuilder's own '&' handling
    // was taught about a MemberAccess operand at all (see
    // IRBuilder.cpp's own Unary "&" case).
    | base=condExpr '.' name=IDENT ('[' idx=expr ']')?   # memberAccessExpr
    | base=condExpr '->' name=IDENT ('[' idx=expr ']')?  # memberAccessPtrExpr
    // Calling a function-pointer member directly (`o.fn(1, 2)`,
    // `p->fn(1, 2)`) rather than through callPtrExpr's own extra parens
    // (`(o.fn)(1, 2)`, still the only form a plain non-member computed
    // callee can take - see callExpr/callPtrExpr above). BuildAst.cpp
    // lowers this to the exact same ExprKind::CallPtr a parenthesized
    // callee builds, with `lhs` the member-read itself (MemberAccess) -
    // this is purely sugar, not a new call shape. No ambiguity with
    // memberAccessExpr/memberAccessPtrExpr above: a '(' immediately after
    // the member name can only start this alternative, never theirs
    // (whose own optional suffix is '[idx]', never '(...)').
    | base=condExpr '.' name=IDENT '(' argList? ')'      # memberCallExpr
    | base=condExpr '->' name=IDENT '(' argList? ')'     # memberCallPtrExpr
    // A cast sits here, not up with parenExpr/callPtrExpr above: real C's own
    // precedence has postfix '.'/'->'/call bind tighter than a prefix cast, so
    // `(int16_t)dn->ops->write(args)` has to parse as `(int16_t)(dn->ops->write(args))`,
    // not `((int16_t)dn)->ops->write(args)` - same reasoning as addrOfExpr/derefExpr's own
    // placement below relative to memberAccessExpr/memberAccessPtrExpr above (see that
    // comment). No ambiguity with parenExpr/callPtrExpr above regardless of listing order:
    // typeSpec always starts with one of char/short/int/long/signed/unsigned, none of which
    // can start an expr, so ANTLR tells these apart by their first token after '('.
    | '(' typeSpec ')' condExpr                       # castExpr
    // A cast to a function-pointer type - '(void (*)(void))addr', the
    // anonymous-type-name counterpart of structMember's own named
    // function-pointer declarator ('(' '*' IDENT ')' above): no
    // ambiguity with castExpr above for the same reason parenExpr/
    // callPtrExpr aren't ambiguous with it - a plain typeSpec can never
    // be followed by '(' before this rule's own closing ')', so ANTLR
    // tells the two apart once it sees that extra '(' '*' ')'.
    // BuildAst.cpp's buildFuncPtrType (already used for a function-
    // pointer local/param/struct-member) builds this cast's own type
    // too, one pointer level above the declared return type.
    | '(' returnTypeSpec '(' '*' ')' '(' funcPtrParamTypeList? ')' ')' condExpr   # funcPtrCastExpr
    | '*' condExpr                                    # derefExpr
    | '&' condExpr                                    # addrOfExpr
    | op=('-'|'!'|'~') condExpr                        # unaryExpr
    // Prefix '++'/'--' - same three assignable-target shapes as the
    // postfix form above, operator first; sits at this same tier as
    // the other prefix unary operators, matching real C.
    | op=('++'|'--') IDENT                            # preIncDecVarExpr
    | op=('++'|'--') IDENT ('[' idx+=expr ']')+       # preIncDecIndexExpr
    | op=('++'|'--') '*' ptr=condExpr                 # preIncDecDerefExpr
    | condExpr op=('*'|'/'|'%') condExpr               # mulExpr
    | condExpr op=('+'|'-') condExpr                   # addExpr
    | condExpr op=('<<'|'>>') condExpr                 # shiftExpr
    | condExpr op=('<'|'<='|'>'|'>=') condExpr         # relExpr
    | condExpr op=('=='|'!=') condExpr                 # eqExpr
    | condExpr '&' condExpr                            # bitAndExpr
    | condExpr '^' condExpr                            # bitXorExpr
    | condExpr '|' condExpr                            # bitOrExpr
    | condExpr '&&' condExpr                           # andExpr
    | condExpr '||' condExpr                           # orExpr
    // Loosest of all (same placement real C uses: looser than '||',
    // but above assignment - reached only through expr's exprCond
    // alternative or one of the `expr`-typed primaries above, e.g.
    // inside a call argument or an array index). Right-associative for
    // the chained `a ? b : c ? d : e` case (meaning `a ? b : (c ? d :
    // e)`): 'then' is a full expr (so an assignment is allowed there
    // unparenthesized, same as real C's own grammar), 'else' recurses
    // back into condExpr to pick up another ternary (or anything
    // tighter) without needing its own parens.
    | <assoc=right> cond=condExpr '?' then=expr ':' els=condExpr      # ternaryExpr
    ;

argList
    : expr (',' expr)*
    ;
