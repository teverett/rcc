# The rcc language and object model

This is the language-level reference for rcc's own C subset, plus the
handful of project-specific choices (its own COFF variant, its
`asm { ... }` escape hatch, its text preprocessor) that don't belong in
`docs/building.md`/`docs/using.md` (the CLI) or `docs/platforms.md`
(what each backend's own hardware is).

## The language subset

Types: `char`, `short`, `int`, `long`, `long long`, each `signed`
(the default) or `unsigned`; a pointer to any of those, at any depth
(`T*`, `T**`, ...); `void*` (at any depth); a fixed-size array of any
of those or of a pointer; a function-pointer declarator (`int
(*fp)(int);`, as a local, parameter, or struct member - see "Function
pointers" below). A function always declares an explicit return type
and may be declared with a trailing `;` instead of a body as a
prototype, resolved by name against whichever file actually defines it
regardless of textual order. `void` is also a valid return type (a
function that returns no value, via a bare `return;` or by falling off
its closing `}`) - that's the only place a bare `void` (not `void*`)
is ever legal; see "Scope and limitations" below.

Expressions: the usual arithmetic/comparison/logical/bitwise operators
(see "Bitwise operators" below for that group specifically), `=` and
the ten compound-assignment operators (`+= -= *= /= %= &= ^= |= <<=
>>=`), prefix/postfix `++`/`--`, the ternary operator (`cond ? then :
els`), `&`/`*` (address-of/dereference), `arr[i]` indexing, `f(...)`
calls (including a call through a computed address, `(expr)(args)`,
or directly through a function-pointer struct member, `o.fn(args)`/
`p->fn(args)` — see "Function pointers" below), an explicit `(type)expr` cast,
`sizeof(type)`/`sizeof(expr)`, and the three literal forms: a `NUMBER`
(with an optional `u`/`U`/`l`/`L`/`ll`/`LL` integer suffix picking its
type, same spelling as ISO C), a `CHARLIT` (`'x'`), and a `STRINGLIT`
(`"..."`) — see "Scope and limitations" below for what each literal
form does and doesn't support.

Statements: `{ }` blocks, `if`/`else`, `while`, `for` (desugared into
a block containing a `while`, with the post-statement kept separate so
`continue` still runs it — see `IR.h`'s own `Stmt::postStmt`),
`return`, `break`, `continue`, `switch`/`case`/`default` (real C
fallthrough; desugared entirely in `IRBuilder.cpp` into a `Block` of
comparisons dispatching into a sequence of `StmtKind::Label`-marked
case bodies joined by `StmtKind::Goto` — see `IR.h`'s own comment on
why those two exist at the IR level, and IRBuilder's `buildSwitch`),
`goto`/labels (`name: stmt` attaches to exactly that one statement,
same as real C — a label opens no scope of its own, so a declaration
right after one stays visible to whatever follows in the enclosing
block; labels have function scope, resolved against a table collected
before the function body is built, so a forward `goto` works — see
IRBuilder's `collectLabels`), a local declaration (scalar or array,
optionally initialized), a bare expression statement, and
`asm { ... }` (see "Inline asm" below).

Not in this subset: `union`/`typedef`, floating point, variadic
functions, and designated initializers. `struct` is supported, in the
narrower form described in "Structs" below; `enum` is supported too,
in the narrower form described in "Enums" below.

## Scope and limitations

Deliberate simplifications, not bugs:

- A bare `void` (not `void*`) is only ever a function's return type -
  it never appears as a variable/parameter type, a cast/`sizeof`
  operand, an array element type, etc.; none of those parse (`void*`
  is fine in every one of those spots - see "Void pointers" below). A
  `void` function's `return;` must have no value (`return expr;` is a
  compile error), and calling one is only valid as a bare expression
  statement - using its (nonexistent) result as a value anywhere else
  (an operand, an argument, assigned, `sizeof`'d, ...) is a compile
  error too.
- Integer promotion always promotes a sub-`int`-rank operand to
  **signed** `int`, even in the rare case where real C would promote
  `unsigned short` to `unsigned int` because `short`/`int` happen to
  be the same width on a given target.
- The "usual arithmetic conversions" pick the operand of strictly
  greater rank (`char` < `short` < `int` < `long` < `long long`, the
  fixed order ISO C itself specifies) independent of a target's actual
  per-type widths; on equal rank, unsigned wins. The classic edge case
  where a same-width higher-rank signed type can't represent a
  lower-rank unsigned type's full range (forcing both to an unsigned
  version of the higher-rank type) isn't implemented — this keeps
  promotion entirely target-independent, with no width table needed to
  rank two types against each other (see `src/Type.h`/`src/Type.cpp`).
- An unsuffixed numeric literal is always `int`; it does not
  auto-widen to `long`/`long long` on overflow — use a suffix (`10L`,
  `4000000000UL`) for anything that needs to be wider.
- A `NUMBER` follows ISO C's integer-constant spelling: decimal
  (`[1-9][0-9]*`), a leading-zero octal constant (`0[0-7]*`), or a
  `0x`/`0X` hex constant, each with the usual integer suffix
  (`CLexer.g4`'s own token). `0` itself parses as decimal zero, not as
  an octal prefix with no digits.
- A real pointer (`T*`) has scaled arithmetic (`p + 1` moves by
  `sizeof(T)`) and a typed dereference (`*p` reads/writes exactly
  `sizeof(T)`, correctly sign/zero-extended); a plain `int` used as an
  untyped address (the language's original, still-fully-supported
  style, from before `T*` existed) keeps unscaled, native-word-
  granular arithmetic and a full-native-word dereference regardless of
  what it conceptually points to. Pick a real `T*` for anything that
  needs correct, portable scaling.
- An array never implicitly decays to a pointer — indexing (`arr[i]`)
  or an explicit `&arr[0]`/`&arr` is required to get its address; a
  bare array name used anywhere else is a compile error.
- An array may have more than one dimension (`int a[3][4];`, any of a
  global, local, `static` local, or `extern` declaration); each
  dimension is a separate `[N]` on the declarator, and an access
  subscripts every one of them at once (`a[i][j]`, never `a[i]` alone
  on a multi-dimensional array). Storage is row-major and flat — the
  same single `arraySize` words as an ordinary one-dimensional array,
  just with the frontend combining `a[i][j]` into one linear offset
  (`i*4 + j` here) before IRBuilder ever sees it, so no codegen backend
  needs to know the difference. A flat initializer list still works
  (`int a[2][3] = {1,2,3,4,5,6};`, filling row-major); a struct member,
  by contrast, stays one-dimensional only (`int arr[N]`, no `[N][M]`).
- An array's initializer is always a literal list (`{1, -2, 3}`; each
  literal may be negated), or a bare symbol name standing for that
  symbol's own address — the
  dispatch-table idiom a jump table needs (`int t[] = {f, g};`) — never
  a general expression. Under real separate compilation, a bare name
  here (or after `&`) that isn't defined, called, or declared `extern`
  somewhere earlier in *this* file is a compile error, not a silent
  guess — see "Extern declarations" below for why and what to add.
- `CHARLIT` (`'x'`) is exactly one raw character between the quotes, or one escape of the
  same set `STRINGLIT` supports below (with `\'` in place of `\"`): `\\ \' \n \t \r`, an octal
  escape (`\ooo`, 1-3 octal digits), or a hex escape (`\xhh...`, one or more hex digits) —
  `'\n'`, `'\t'`, `'\101'` (`'A'`) and so on all work, the same spelling as ISO C's.
- `STRINGLIT` (`"..."`) supports `\\ \" \n \t \r`, an octal escape
  (`\ooo`, 1-3 octal digits, e.g. `\101` is `'A'`), and a hex escape
  (`\xhh...`, one or more hex digits), all with the same spelling as
  ISO C's; an escape value wider than a byte truncates to its low 8
  bits, also matching ISO C's own overflow behavior. Still no line
  continuation (a string literal can't span a physical line) — unlike
  the escape set above, that's not a per-string-literal feature in
  real C either (it's a universal backslash-newline splice applied to
  the whole source before tokenizing, phase 2 of translation), and
  this project doesn't support it anywhere, including inside a
  multi-line `#define` (see `src/preprocessor/Preprocessor.cpp`'s own
  header comment). It lowers to the address of an
  anonymous, NUL-terminated `char` array holding its decoded bytes —
  exactly what `&someCharArray` already means for a hand-declared one
  (see `IRBuilder.cpp`'s own `buildExpr` case for `ExprKind::
  StringLit`), so no backend needs its own string-literal codegen at
  all.

## Void pointers

`void*` (at any depth, `void**`, ...) is a pointer value with no known
pointee: usable as a local/global/`extern`/`static` local, a struct
member, a parameter or return type, a cast target, and a `sizeof`
operand, same as any other pointer, and freely assignable to/from any
other pointer type (this subset has no stricter pointer-compatibility
checking than that to begin with — see `IRBuilder.cpp`'s own
`wrapConvert`). What it *can't* do is anything that needs a pointee
width: dereferencing it (`*p`), indexing it (`p[i]`), or pointer
arithmetic on it (`p + 1`, `p++`, `p - q`, ...) are all compile
errors — cast to a concrete `T*` first. A bare `void` (not `void*`)
is still never a type of its own anywhere — see "Scope and
limitations" above.

## Function pointers

A function-pointer declarator — `RetType (*name)(ParamTypes);`, as a
local (optionally initialized, `int (*fp)(int) = &f;`), a parameter,
or a struct member — declares `name` with the same plain, untyped
pointer value a computed function address already was via a bare `int
fp;` (the dispatch-table idiom described under "Extern declarations"
below): its own `ParamTypes` are checked for being well-formed types
but not otherwise retained or enforced anywhere, the declared return
type becomes `name`'s own pointer type one level up (`void
(*h)(int);`'s `h` is a `void*`). The same shape, anonymous (no
`name`), also works as a cast's own type-name —
`(RetType (*)(ParamTypes))expr`, e.g. `(void (*)(void))addr` — for
casting a plain address value to a callable function pointer in one
step, same `ParamTypes`/return-type handling as the named declarator
form. Calling through either is exactly
`IR.h`'s `ExprKind::CallPtr` — a parenthesized callee expression,
`(name)(args)`. A function-pointer struct member can also be called
directly, without the extra parens: `o.fn(args)`/`p->fn(args)` is pure
grammar sugar for `(o.fn)(args)`/`(p->fn)(args)` (see
`grammar/c/CParser.g4`'s own `memberCallExpr`/`memberCallPtrExpr`),
including chained through more than one pointer
(`dn->ops->write(args)`, the usual OS-kernel syscall-dispatch-table
shape). There's no separate function-pointer *type* distinct from an
ordinary pointer's, and no comma-list mixing a function-pointer
declarator with a plain scalar one (`int (*fp)(int), x;` doesn't parse
— declare `x` separately).

An argument passes through with no conversion — there's no declared
callee signature to convert against until the callee is known, which
it never is at compile time (the same passthrough an unprototyped
external call's own arguments already get) — and only compiles on a
target whose own backend has been taught to pass arguments through an
indirect call (`Type.h`'s own `TypeWidths::supportsCallPtrArgs`,
`false` by default, the same safe-default pattern `floatUnits`/
`doubleUnits` use): a 0-argument call through a computed address
(`(name)()`/`o.fn()`) works on every target already; a call with real
arguments works on every target except `pic16` (whose hardware has no
indirect-jump mechanism at all — calling through a function pointer,
0-argument or otherwise, is rejected outright there) and `arm64`'s own
hosted ABI (register-passed arguments there risk clobbering the
callee's own address before it's used — see `Arm64Codegen.cpp`'s own
comment); either gap is a clear compile error, never a silent
miscompile, on the target that has it (see any other backend's own
`genCallPtr()` for what the fix takes: pushing each argument the same
way an ordinary call to a statically-known function already does,
then evaluating the computed callee address last).

A computed call's own result is always plain `int` — there's no
declared return type to use instead, for the same "callee unknown at
compile time" reason its arguments aren't converted — so calling
through a function pointer whose real return type is wider than `int`
on this target (e.g. `long` on `--target=6502`, where `int` is 2 bytes
but `long` is 4) silently reads back only `int`'s own narrow portion
of the real result; see [`docs/known-bugs.md`](known-bugs.md)'s entry
on this. Pick a function pointer whose pointee never returns wider
than `int` on whichever target matters, or avoid using the result of
a computed call that might.

## Structs

`struct Tag { member; ... };` at file scope only (no nested, local, or
anonymous struct definitions, and no standalone forward-declaration
statement like `struct Tag;`). A by-value member (another struct, or a
fixed-size array of one) must still name an already-defined tag, since
its own offset depends on that struct's real size. A pointer member is
exempt from that ordering — a pointer is always one machine word wide
regardless of its pointee — so a struct may name itself through a
pointer field (`struct Node { struct Node *next; };`), or two structs
may point to each other regardless of which is defined first, as long
as every tag used anywhere is defined somewhere in the file. A member
is any type this subset otherwise supports, laid out in declaration order
with each member aligned to its own width and the struct's own overall
size padded up to its widest member's alignment (so an array of a
struct, or a struct nested inside another, always starts aligned).
`sizeof(struct Tag)` and `struct Tag *` (any depth) both work the same
as for any other type.

Member access is `expr.name` or `expr->name` (indexing straight into
an array member in the same step, e.g. `buf.data[2]`, is allowed too),
chainable (`a.b.c`), and works as both a read and an assignment target
(`=` and the compound-assignment operators). `.` requires a struct
value on its left (a variable, an array element, a dereferenced
pointer, or another member); `->` requires a pointer to one. `.`/`->`
bind tighter than prefix `&`/`*`, same as real C's own postfix-vs-
prefix precedence, so `&base.name`/`&base->name` (at any chaining
depth, e.g. `&from->ctx.a`) take the member's own address correctly —
see `IRBuilder.cpp`'s own `ExprKind::Unary` `"&"` case.

An optional `@packed` after the tag (`struct Tag @packed { ... };`)
disables inter-member padding: every member is laid out back-to-back
with no gaps, the struct's own alignment becomes 1, and its overall
size is the exact byte sum with no trailing padding either (see
`src/StructLayout.h`/`src/StructLayout.cpp`). See
[`docs/known-bugs.md`](known-bugs.md) for a target-specific case where
this can still misalign a packed struct in memory.

Not supported: passing or returning a struct by value (only a pointer
to one, as a parameter or return type), whole-struct assignment
(`a = b` where both are struct-typed), a struct initializer (`= {...}`
on a struct-typed declaration, including an array of structs — a
struct variable starts uninitialized, like any other local with no
initializer, or implicitly zero-filled as a global, like any other
global), and an array of structs at file scope (a local array of
structs works; see `IRBuilder.cpp`'s own comment on why only the global
case is excluded). Each of these is a compile error, not a silent
miscompile.

## Unions

`union Tag { member; ... };` — same declaration shape as `struct` (file
scope only, no nested/local/anonymous definitions, no forward
declaration, a struct and a union share one tag namespace so `struct
Foo {...}; union Foo {...};` is a redefinition), and the exact same
member grammar (a union may have a function-pointer member too), but
every member starts at byte offset 0 and overlaps the same storage,
instead of each getting its own: `sizeof(union Tag)` is its widest
member's own size, never the sum (see `src/StructLayout.cpp`'s own
`computeUnionLayout()`, alongside `struct`'s `computeStructLayout()`).
Writing through one member and reading back through another ("type
punning") sees whatever bytes the write actually left there:

```c
union pun {
    int i;
    char bytes[4];
};

int lowByte(union pun *p) {
    p->i = 0x01020304;
    return p->bytes[0];  // target-endianness-dependent, not 0x04 or 0x01 universally
}
```

`.`/`->`, `@packed` (forcing alignment to 1 - meaningless for the
members' own offsets, which are already all 0, but still affects the
union's own overall alignment), and every one of struct's own "Not
supported" restrictions (no by-value parameter/return, no whole-union
assignment, no initializer, no array of unions at file scope) all work
and apply exactly the way they do for `struct` — see "Structs" above
for the details each shares. Also not yet supported: `volatile`/
`const`/`register` on a union member (the same gap `struct` has — see
"Const declarations"/"Volatile declarations" above) and anonymous
unions (a union member must still be named and accessed through its
own name, unlike real C11's anonymous-union members).

## Enums

`enum Tag { Member, ... };` at file scope only, same as `struct` — no
forward declaration (a tag must be fully defined, textually, before
any use of it or of its members). Unlike `struct`, an enum has no
runtime representation of its own at all: `enum Tag` is just another
spelling for `int` once resolved, and every member is a plain `int`
compile-time constant, substituted directly wherever it's used —
nothing downstream of parsing (the IR, any backend) ever sees `enum`
in any form. `sizeof(enum Tag)` is therefore always exactly
`sizeof(int)`.

A member with no `= value` takes the previous member's value plus one
(`0` for the first member); a member that gives one may reuse an
already-assigned value, same as real C, but may not reuse an
already-declared member's own *name* — nor may a tag be reused. A
member's value must be a plain (optionally negated) integer literal,
not a general expression (the same restriction a `struct` member's
array size already has).

An enum constant is usable anywhere a `NUMBER` literal already was: as
a general expression, a `switch`'s `case` label, and a global's or
`static` local's initializer. It is *not* usable as an array size
(that grammar slot only ever takes a literal `NUMBER`) or as an array
initializer element: that slot also accepts a bare identifier, but
only as a function/global's own address (the dispatch-table idiom —
see "Scope and limitations" above), never as an enum constant's value.

An enum constant shares no namespace-collision checking with ordinary
variables/parameters/functions (this subset's symbol tables for those
are built later, in `IRBuilder`, after enum constants are already
resolved away in `BuildAst.cpp`) — avoid reusing an enum member's name
for a variable, parameter, or function in the same file; doing so is
not diagnosed, and the enum constant always wins at any later use of
that name.

## Bitwise operators

`&`, `^`, `|`, `<<`, `>>`, `~` sit at the same relative precedence real
C puts them: shifts bind tighter than relational comparisons but
looser than `+`/`-`; `&`/`^`/`|` bind looser than equality but tighter
than `&&` (see `grammar/c/CParser.g4`'s own `condExpr`). Every backend
implements all of them, but not always with a single matching native
instruction — a backend missing some piece of hardware synthesizes it
from what it does have (e.g. PDP-7 has no hardware `or` and no
variable-count shift instruction, so `|` and `<<`/`>>` are built from
instructions it does have — see `Pdp7Codegen.cpp`'s own comments at
each one).

## Placement

A function or global declared with a trailing `@ addr` (e.g.
`int vector() @ 020 { ... }`) pins its entry point/storage to an exact
spot instead of wherever the backend would otherwise lay it out —
meant for things a real machine's own hardware fixes in place
regardless of what the compiler would pick, like a kernel's interrupt/
trap vector cells. See `docs/ir.md`'s own "Fixed absolute placement"
for exactly what `addr` means and how each backend applies it.

## Non-recursion

A function declared with a leading `@nonrecursive` (e.g.
`int pget(int fileOffset) @nonrecursive { ... }`) asserts that no
activation of it is ever concurrent with another: it's never called
while an earlier call to it is still on the stack, whether directly
(`pget` calling `pget`), indirectly through other functions
(`pget` → `helper` → `pget`), or through re-entry while it's already
running (an interrupt handler calling back into it).

Why this matters: on a target with no base+offset addressing mode
(e.g. pdp7), a function's own locals/parameters normally need a real,
per-call stack frame addressed through a frame-pointer register — every
read or write costs several words just computing that address, on top
of the actual load/store. A function that's provably never re-entered
doesn't need that: its locals can each get one fixed, shared storage
cell instead, the same low-cost scheme already used for a "leaf"
function (one that makes no call at all). `@nonrecursive` extends that
same scheme to a function that *does* call others, as long as the
assertion holds — see `src/codegen/pdp7/Pdp7Codegen.h`'s own "Leaf fast
path" comment for pdp7's own use of it; a backend with no such scheme is
free to ignore the flag entirely, the same way most backends don't
special-case a call-free leaf either.

**What the compiler checks, and what it doesn't:** rcc rejects a
`@nonrecursive` function whose own call graph, followed only through
functions *defined in this same file*, leads back to itself — direct
self-calls and same-file mutual recursion are both caught at compile
time. It can't see through a call to a function declared `extern` (a
real file boundary) or through an indirect call via a computed function
pointer (the actual callee isn't known until runtime) — for either of
those, getting `@nonrecursive` right is the programmer's own
responsibility, the same way `@packed`'s wire-layout promise on a
struct is. Getting it wrong is a silent miscompile (two activations
sharing one cell, corrupting each other's locals), not a caught error,
so this is for code the programmer already knows is non-reentrant by
construction — e.g. a single-threaded kernel's own non-interrupt-driven
subroutines — not a request the compiler will verify end to end.

A `@nonrecursive` function still follows the ordinary C calling
convention from its *callers'* side — nothing about calling it changes.
It may still have a wide, array, or `struct`-typed local or parameter;
those always need a real address regardless of reentrancy, so they keep
their ordinary frame-relative storage even on an otherwise-eligible
`@nonrecursive` function.

## Inline asm

`asm { ... }` is an escape hatch, not a parsed sub-language: the raw
text between the braces is emitted into the generated assembly exactly
as written, with no attempt by rcc to understand it — meant for real
hardware instructions this C subset has no portable expression for at
all (e.g. the PDP-7 disk controller's raw IOT instructions). It's
target-specific by construction (the text has to already be valid
assembly for whichever `--target` is compiling it), has no return
value, and it's the caller's own job to leave registers/the
accumulator in a sane state around it — rcc doesn't track what an
`asm` block does to them. The text is checked against the shared
assembly grammar (`docs/asm.md`) while the C source is parsed (except on
`68000`, `pdp11` and the VAX targets, whose assemblers parse their own Motorola,
MACRO-11 and VAX MACRO syntax and do that check themselves when the block is assembled); a syntax
error there, like an assembler error from a backend that maps asm lines
back to C, names the C source line of the offending asm line and quotes
that line.

A global or `static` local only ever touched inside an `asm { }` block
(never read, written, or `&`-taken from ordinary C) still survives the IR
optimizer's dead-code/unused-global passes: both scan an asm block's raw
text for any global/local's own name before concluding nothing uses it.
This is a conservative substring check, not real symbol resolution into
unparsed target assembly, so it can only ever keep something alive that
the block doesn't really touch, never discard something that it does.

In a whole-program compile (not `--format=coff`/`elf`/`macho`), a
file-scope `static` variable or function is reachable from an `asm { }`
block by its ordinary, unmangled C name (prefixed the same way a non-
`static` one is, e.g. `g_name`/`fn_name`) as long as nothing else in the
same compile needs a different, same-named `static` kept distinct for
link-time uniqueness; only then does it fall back to an internal mangled
label that can't be spelled from C source at all. Under real separate
compilation, a `static`'s label always stays mangled (there's no way to
know at compile time whether some other, independently compiled file
also declares one by the same name); on `6502`, a `static` that an
`asm { }` block in its own file actually reaches by its plain name still
gets that name bound as an extra, intra-file-only alias, so the same
plain spelling still works there too.

## Preprocessor

A small, from-scratch text-level preprocessor runs line-by-line over
the raw source, entirely before the ANTLR lexer/parser ever see it:
`#include "file"` / `#include <file>`, `#define NAME` / `#define NAME
value` (object-like and function-like, including variadic macros,
`#` stringizing, and `##` token pasting), `#undef`, `#ifdef`/`#ifndef`/`#if`/
`#elif`/`#else`/`#endif` (`#if`/`#elif` evaluate a small integer-
constant-expression language: `defined`, integer literals, `! - + * /
% == != < <= > >= && ||`, parens, real C precedence — an undefined
identifier evaluates to `0`, same as real cpp), `#pragma once`
(other `#pragma` forms are silently ignored), `#error message`,
`#warning message`, and `#line NUM ["file"]` (retargets the file/line
reported in diagnostics and `__LINE__`/`__FILE__` for everything after
it, until the next `#line` or the end of the current file).
`__LINE__`/`__FILE__`/`__DATE__`/`__TIME__` are predefined, alongside a
target macro for whichever backend is active (`__PDP7__`, `__8086__`,
etc. — see `main.cpp`'s own table). `__LINE__` substitutes as a plain
integer literal; `__FILE__`/`__DATE__`/`__TIME__` substitute as a real
string literal, valid anywhere one is (`int p; p = __FILE__;`).

Macro names are expanded only in preprocessing tokens, not inside
string/character literals or comments. `#if`/`#ifdef` nesting must
balance within a single included file, and downstream line numbers after
an `#include` are approximate.

## COFF object files

rcc's own `--format=coff` is a real relocatable object (one `.text`
section, one `.bss` size reservation, a symbol table, a relocation
table). For every target except the `i386-windows` hosted triple, it's
a **deliberate, non-standard** choice: COFF has no historical tie to
any target this project supports (PDP-7 predates it entirely; real
16-bit 8086/DOS tooling used OMF, not COFF). Each such object uses its
own custom, unregistered `Machine` value, which existing tooling's
COFF readers (`objdump` included) reject outright as "not a valid
object file" purely because of that one unrecognized field — this is
expected, not a bug: rcc's COFF is one of several interchangeable
object-container formats it defines purely for its own `--link` step
(alongside ELF/Mach-O/a.out), never meant for interop with a real,
independent COFF toolchain. `i386-windows` is the exception: it uses
the standard `IMAGE_FILE_MACHINE_I386` value and standard COFF
relocation/symbol records, producing real objects and `.lib` libraries
that interoperate with other Windows toolchains — see
[`docs/using.md`](using.md)'s "Hosted executables" section. See
`src/fileformat/coff/CoffFormat.h`'s own header comment for the full
reasoning.

## Extern declarations

Under real separate compilation (`--format=coff`/`elf`/`macho`/`aout`,
each file its own, genuinely independent compile — see
[`docs/using.md`](using.md)'s "Link mode"), a plain, **unambiguous**
reference to a name this file doesn't itself define still just works
with no declaration at all: a call (`f(...)`) can only mean a function,
a plain variable read/write (`x`, `x = 1`) can only mean data, so the
first one of either seen in the file silently creates the right kind
of external placeholder (resolved for real later, at `--link` time).
Such an undeclared function is assumed to return `int`, and its
arguments are passed as they are; a prototype (`long f(long a);`, with
or without `extern`) gives the call the real signature instead, so its
arguments are converted to the parameter types and its result read back
at the declared return type.

Taking a bare name's own *address* — `&name`, naming it directly as an
array-initializer element (`int t[] = {name};`, the dispatch-table
idiom), or passing/assigning it as a plain value with no `&` at all
(`register_callback(handler);`, handing a function name straight to a
function-pointer parameter) — is different: there's no way to tell a
function address from a data address apart from the syntax alone, so
guessing which kind a bare name refers to would be wrong exactly half
the time, producing a confusing `undefined symbol 'FN_x'`/`'G_x'` from
`--link`, not from the compile that actually made the wrong call. So
every one of those three shapes requires the name to already be known
by the time it's reached — defined in this file, already called/read
earlier in it, or explicitly declared with `extern` — rather than
guessing:

```c
extern int iget(int inum);   // a function defined elsewhere
extern int inode[16];        // an array defined elsewhere
extern int nextId;           // a scalar defined elsewhere
extern void onReady(void (*cb)(void));  // a function defined elsewhere

int dispatch[2] = {iget, inode};  // now unambiguous - no guessing

int main() {
    onReady(iget);  // likewise - 'iget' is already known to be a function
    return &nextId;
}
```

An `extern` function declaration is always bodyless (`;`, never a
block) and takes no `@addr` (that's meaningful only for a real
definition, which lives in whichever file actually has one). An
`extern` global (scalar or array) likewise takes no initializer and no
`@addr`, and an array one states its real size directly (`[16]` above)
since there's no initializer here to infer it from. Declaring the same
name both `extern` and for-real-in-this-file, or `extern` twice, is a
compile error, same as any other redeclaration.

This has no effect at all outside real separate compilation (a plain
`--format=asm`/`raw`/... whole-program compile already sees every name
in the one file it's given, so there's never anything ambiguous to
declare).

## Static declarations

`static` has two different uses, same as real C:

A file-scope `static` on a global or a function gives it **internal
linkage**: it's still an ordinary global/function in this file, but
it's never resolved against another file's `extern` declaration of the
same name, and never collides with another file's own same-named
`static` under real separate compilation (`--format=coff`/`elf`/`macho`
+ `--link`) — each file's `static int counter;`/`static int helper()
{...}` is its own, independent symbol, even if another file happens to
declare one with the identical name. (`extern` and `static` are
mutually exclusive on the same declaration — a name defined in this
file is either visible to other files or it isn't.)

A block-scope `static` local has **static storage duration**: one
persistent storage location that exists for the whole program, not a
fresh one per call, initialized exactly once (before `main` runs, like
a global) rather than every time its declaration statement executes.

```c
int next() {
    static int calls = 0;  // initialized once, not on every call
    calls = calls + 1;
    return calls;
}
```

Calling `next()` three times returns `1`, `2`, `3` — `calls` keeps its
value across calls, unlike an ordinary (non-`static`) local, which is a
fresh, uninitialized frame slot every time its enclosing block is
entered. A `static` local's own name still obeys ordinary block
scoping (invisible outside its function, shadowable the same way a
plain local is) — only its *storage* behaves like a global's.

A `static` local's initializer, same as a global's, must be a
plain (optionally negated) integer literal or array-initializer list —
it's evaluated once, at compile time, not as a runtime expression on
each call, so there's no runtime value available to initialize it
from. A `static` local with no initializer starts at zero, same as an
uninitialized global. The same restrictions a global has otherwise
(see "Structs" above) apply here too — e.g. no struct initializer, no
array of struct.

## Const declarations

`const` marks a global, a local, or a function parameter as **never
written to after its declaration**: an assignment, compound-assignment
(`+=` etc.), or `++`/`--` naming it directly is a compile error.

```c
const int limit = 10;

int clamp(const int x) {
    const int half = limit / 2;
    return x > half ? half : x;
}
```

`const` can combine with `static` (`static const int x = 1;`) and with
`extern` (`extern const int x;` — the usual rule that an `extern`
declaration takes no initializer still applies). A non-`extern` `const`
global or local must have an initializer — there would otherwise be no
way to ever give it a value.

`const` is tracked only on the declared name itself, not per
pointer-indirection level: this subset's `Type` has no separate
pointer-vs-pointee qualifier (see `src/Type.h`'s own `ptrDepth`), so
`const int *p` and `int *const p` aren't distinguished, and writing
through a pointer (`*p = x`, `p[i] = x`) is never rejected on `const`
grounds even if `p` itself is `const` — only reassigning `p` itself
would be. A `const` array's elements, by contrast, *are* protected
(`arr[i] = x` on a `const` array is rejected), since an array element
is addressed directly off the array's own slot, not through a separate
pointer value.

## Register declarations

`register` may appear on a local declaration or a function parameter
(not on a file-scope global, and not combined with `static` on the
same local - real C's own storage-class specifiers are mutually
exclusive there), same as real C:

```c
int add(register int a, register const int b) {
    register int sum = a + b;
    return sum;
}
```

It's accepted and otherwise has no effect: this subset's ordinary
(non-`static`) locals already get a plain stack-frame slot, so there's
no separate "non-register" allocation for `register` to differ from -
real C compilers are likewise free to ignore it. When combined with
`const` on the same declaration, `register` comes first (`register
const int x`, not `const register int x`), same fixed order the
grammar's other storage-class-specifier-then-`const` alternatives
(`extern`/`static`) use.

## Volatile declarations

`volatile` marks a global, a local, or a function parameter as a real
access on every read and write: the optimizer never drops, merges,
reorders relative to another volatile access, or substitutes a cached
value for one, even when nothing in this function's own source
appears to need the fresh value:

```c
volatile int status_reg;

int poll(void) {
    while (status_reg == 0) {
        // busy-wait for hardware (or an interrupt handler) to set it
    }
    return status_reg;
}
```

Without `volatile` here, `ConstantPropagation` would read `status_reg`
once and treat every later read in the function as that same known
value - turning `poll`'s loop condition into an infinite (or
never-entered) loop depending on what value happened to be known,
since nothing else in `poll`'s own source ever assigns it. The same
risk applies to `DeadStoreElimination` (an overwritten-with-no-
read-in-between store, or a written-but-never-read slot, are both
still real accesses when volatile), `LocalCSE` (a repeated subexpression
that reads a volatile slot is never cached), `DeadCodeElimination` (a
volatile local's own declaration-time initializer is kept even when
the slot is never referenced again), and `GuardNonNegative`/
`InductionNonNegative` (an `if (x >= 0)`/`for(x=0;...)` proof that `x`
stays non-negative assumes nothing outside this function's own control
flow can change it, which is exactly the assumption `volatile` denies).

Same syntax and placement as `const`/`register` — it may combine with
either (`register`, if present, comes first: `register volatile int
x`, not `volatile register int x`), with `static`, and with `extern`.
Like `const` (see "Const declarations" above), it's tracked only on
the declared name itself, not per pointer-indirection level: `volatile
int *p` and `int *volatile p` aren't distinguished, since this
subset's `Type` has no separate pointer-vs-pointee qualifier - here,
either spelling just marks `p` itself (the pointer variable) volatile,
never its pointee. `volatile` isn't yet available on a `struct` member
- that's the one place `const`'s own existing syntax doesn't reach
either, so `volatile` doesn't extend past it in this first pass (see
`grammar/c/CParser.g4`'s own `param`/`globalDecl`/`simpleStmt` comments).

## Building / Usage

Building rcc from source, and every compile-mode/link-mode
command-line switch, are documented separately — see
[`docs/building.md`](building.md) and [`docs/using.md`](using.md).
