# The rcc K frontend

This is the language-level reference for rcc's K frontend
(`src/frontend/k/KFrontend.h`/`.cpp`, built from
`grammar/k/KLexer.g4`/`KParser.g4` via ANTLR): a `.k` source file
lowers to the same `rcc::AST` (`src/ast/AST.h`) the C/BASIC/Pascal
frontends build, and from there onto the same language-independent
`ir::Program`, optimizers, and every target `Codegen` - see
`src/frontend/Frontend.h`. K is a small, **fully object-oriented**
C-family language with generics - its syntax derives from C but it's
a language of its own, not a C subset. There's nothing at top level
besides a class: no free functions, no global variables (see
`grammar/k/KParser.g4`'s own `externalDecl`) - every piece of data is
a field, every piece of code is a method.

## Scope: in

- **Types**: `int8`/`int16`/`int32`/`int64` (always signed - no
  `unsigned`), mapping onto `Char`/`Short`/`Int`/`Long`
  (`src/Type.h`) by rank; actual storage width is target-defined, the
  same as C's own `int`/`long` sizing on this project's more exotic
  (word-addressed, non-8-bit-byte) targets. `void` is a method's
  return type only, or an explicit empty parameter list (`f(void)`).
- **Locals, one-dimensional arrays** (`T name[N];`) - lower onto
  `LocalDecl` exactly like C's own. **Unlike C, every scalar or array
  declaration needs an initializer**: `int8 x = 0;` and `int32 a[3] =
  [1, 2, 3];` are valid, `int8 x;` and `int32 a[3];` are each a compile
  error - K has no constructors, so this is the only thing standing
  between a class's own field (a `len` counter, say) and starting out
  as uninitialized stack garbage; making it mandatory turns "forgot to
  initialize the counter" from a runtime bug into a compile error. See
  "Static arrays" below for the array form. A class-typed declaration
  (scalar or array) is exempt from this rule, in exchange for never
  being allowed an initializer at all - there's no literal/constructor
  syntax in K to write a class value with, so there's nothing a
  class-typed declaration *could* put in one; it's left exactly as
  uninitialized as a scalar would be without this rule, just with no
  way to ask for anything else.
- **Classes, including generics**: `class Box<T> { T value = 0; T
  get() {...} void set(T v) {...} };`, instantiated as `Box<int32>`. A
  class has member data and methods (`this` inside a method); no
  inheritance, constructors, or access specifiers - a scalar field's
  own initializer (mandatory, same as a local's - see "Class field
  defaults") is the closest thing to one. An unqualified call inside a
  method (`foo(...)`, no receiver) is sugar for `this.foo(...)` -
  there's no free-function namespace left for it to mean anything
  else. See "Classes and generics" below for how this lowers - AST.h
  has no concept of either on its own.
- **One class, `Application`, is the program's entry point** - see
  "The entry point: `Application.main`" below.
- **`if`/`else`, `return`**, and the usual expression operators at C
  precedence (including `sizeof`, a cast, `?:`, and the ten
  compound-assignment operators) - all lower onto their existing
  AST.h counterpart unchanged.
- **`foreach (T x : arr) { ... }`** - K's only loop; see "foreach"
  below.
- **`asm { ... }`** - see "Inline asm" below.

## Scope: out

Free functions and global variables (fully OO - see above),
preprocessor, `typedef`, `struct`/`union`/`enum` (classes cover the
"named aggregate" need), `char`/string literals, inheritance,
constructors, access specifiers, floats, function pointers, `switch`,
`goto`, and general-purpose loops (`while`/`for`/`do` aren't in the
grammar at all - `foreach` is the only loop, and it only iterates a
real array - anything else still has to be written as recursion). A
general initializer list (any form besides a scalar's own plain expression, or
an array's own `[v0, v1, ...]` - see "Static arrays") is still out:
there's no way to initialize a class's fields at its own declaration
site, and no nested-array/multi-dimensional form either, since K's
arrays are one-dimensional only.

## Inline asm

`asm { ... }` is the same escape hatch `docs/language.md`'s own
"Inline asm" describes for C, with identical ground rules: not a
parsed sub-language - the raw text between the braces (K's
`ASM_BEGIN`/`ASM_MODE`/`ASM_TEXT`/`ASM_END` lexer tokens, mirroring
`CLexer.g4`'s own) is emitted into the generated assembly exactly as
written, with no attempt by rcc to understand it. It's legal anywhere
a statement is (inside a method's own body, nested inside `if`), has
no return value, is target-specific by construction (the text has to
already be valid assembly for whichever `--target` is compiling it),
and it's the caller's own job to leave registers in a sane state
around it. The text is checked against the shared assembly grammar
(`docs/asm.md`) while the K source is parsed, same as C's own (except
on the same few targets - `68000`, `pdp11`, the VAX targets - whose
own backend assemblers parse their own vendor syntax and do that
check themselves instead); a syntax error there names the K source
line of the offending asm line and quotes it.

```
class Application {
    int32 main() {
        int32 x = 40;
        asm { mov eax, eax }
        return x + 2;
    }
};
```

## The entry point: `Application.main`

Every target `Codegen` looks for a free function literally named
`main`, taking no parameters (`IRBuilder.cpp`'s own "no 'main' function
defined"/"'main' must take no parameters" checks) - but K has no free
functions at all. A `.k` file meant to be its own executable instead
declares a class named `Application` with a method named `main`
(taking no parameters):

```
class Application {
    int32 n = 0;
    int32 main() { return this.n; }
};
```

`KFrontend.cpp`'s own `buildEntryPoint` synthesizes the real free
`main` every `Codegen` looks for: it builds an `Application` instance
(its own field defaults applied, exactly like any other local of a
class type - see "Class field defaults") and calls `Application__main`
on it, returning whatever that returns (or nothing, if it's void).
`Application` can't be generic (nothing ever supplies its type
argument), and `main` can't take any parameters (nothing is ever there
to pass it any) - both rejected at compile time. A `.k` file with no
`Application` class defines no `main` at all - fine for a file never
linked as its own executable, caught downstream by `IRBuilder.cpp`'s
own check if it ever is.

## Static arrays

A scalar or array declaration needs an initializer - see "Scope: in"
- and an array's own form is a literal element list, `T name[N] =
[v0, v1, ..., v(N-1)];`, exactly `N` elements (`N` the declarator's
own compile-time constant size), each itself a compile-time constant
(an integer literal, optionally negated/complemented - a *local*
array's elements are compile-time constants even though a local
scalar's own initializer can be a full runtime expression, because
`AST.h`'s `ArrayInitElem` has no slot for one - see `KFrontend.cpp`'s
`evalConstInt`). Lowers onto `LocalDecl`'s existing `arrayInit` field,
the same one a dispatch-table-style function-pointer array initializer
already uses in C - nothing new needed anywhere past `KFrontend.cpp`.

A single value followed by `*` instead - `T name[N] = [v*];` - is the
*fill* shorthand: `v` repeated across all `N` elements
(`KFrontend.cpp`'s `evalArrayInit`'s own `ai->STAR()` branch), without
spelling `N` out a second time as a literal list (`[0, 0, 0, ...]`
drifting out of sync with the declarator's own size if one is ever
edited without the other). Most useful for an all-zero buffer, e.g. a
class field array's own default (see "Class field defaults") -
`int8 data[16] = [0*];`.

An array of a *class* type is exempt from needing one (same reasoning
as a bare class-typed scalar - see "Scope: in"): there's no literal
syntax for a class value to put in the list, so `Counter cs[3];` (no
`=` at all) is the only legal way to declare one, and giving it an
initializer of any kind is a compile error.

## foreach

`foreach (T x : arr) { ... }` is K's only loop (see "Scope: out" -
`while`/`for`/`do` aren't in the grammar at all, so anything a
`foreach` can't express has to be written as recursion instead). It
iterates a real array of compile-time-known length - a local array or
a class field array (see "Static arrays"/"Class field defaults") - not
an array *parameter*, which is a bare pointer with no length of its
own to iterate to; passing one is a compile error. `x` is a fresh
variable, scoped to the loop body, holding a copy of each element in
order - assigning to it doesn't write back into `arr`.

```
class Application {
    int32 main() {
        int32 arr[3] = [1, 2, 3];
        int32 sum = 0;
        foreach (int32 x : arr) { sum = sum + x; }
        return sum;    // 6
    }
};
```

It desugars to a plain index-counted loop (`KFrontend.cpp`'s
`lowerForeach`) - `{ int32 __i = 0; while (__i < N) { T x = arr[__i];
...; __i = __i + 1; } }` - over `AST.h`'s existing `StmtKind::While`,
the same node C's own `for`/`while` already lower onto; nothing past
`KFrontend.cpp` (IR, optimizers, any codegen backend) needed a change
to support it.

## Class field defaults

A scalar class field needs an initializer too, same rule and same
reasoning as a local's own (see "Scope: in") - `int32 n = 0;` is
required, `int32 n;` is a compile error - and for the very reason that
rule exists in the first place: K has no constructors, so without it
a class's own counter-like field (`len`, say) starts out as whichever
stack garbage happened to be there, the same way an uninitialized
local already would without the rule. A scalar **array** field needs
one too, the array's own `[v0, v1, ...]` form (see "Static arrays") -
without it, a fixed-capacity buffer field started out just as
uninitialized as a scalar field used to.

The field's own initializer doubles as its *default value*: declaring
a local of that class type (or an element of a local array of one)
synthesizes `name.field = value;` for every scalar field right after
it (or `name.field[i] = value_i;` per element, for an array field),
unrolled once per element for a local array of the class itself
(always a compile-time-constant size, so no real loop - which K has
none of - is needed). This is the only thing standing in for a
constructor - including for `Application` itself, whose defaults
`buildEntryPoint` applies to the one instance it builds (see "The
entry point: `Application.main`").

```
class Counter {
    int32 n = 0;
    void bump() { this.n = this.n + 1; }
};
class Application {
    int32 main() {
        Counter c;       // c.n == 0, no explicit assignment needed
        Counter cs[3];   // cs[0].n == cs[1].n == cs[2].n == 0
        c.bump();
        return c.n;      // 1
    }
};
```

A **class-typed** field, or an **array of a class type**, is exempt
from needing one, in exchange for never being allowed one either
(same shape as the top-level class-typed/array-of-class-type
exemptions above): ordinary composition, with no literal syntax for a
class value to put in either a scalar initializer or an element list.
Giving either one an initializer is a compile error, same message
shape as a class-typed
local's own.

## Classes and generics

rcc's AST (and the IR beneath it) only has structs and plain
functions - no notion of a method or a type parameter. This frontend
lowers both by monomorphization, the same idea a C++ template or a
Rust/Go generic uses:

- A class is a *template* until the program names a concrete
  instantiation of it (`Box<int32>`, or a bare `Point` for a
  non-generic class - itself just a template with zero type
  parameters). Each distinct instantiation, identified by its own
  mangled tag (`ClassName` or `ClassName_arg1_arg2...` - e.g.
  `Box_int32`, or `Box_Box_int32` for `Box<Box<int32>>`), is built
  exactly once: a `StructDecl` for its fields (substituting every type
  parameter for its concrete argument) plus one free `FunctionDecl`
  per method, named `<tag>__<methodName>`, with an implicit
  pointer-to-struct `this` parameter prepended. A class never named by
  any concrete instantiation anywhere in the file emits nothing.
- `this` lowers onto that hidden pointer parameter - `this.x` becomes
  an ordinary member access through a pointer, no different from a
  real C `p->x` once built, even though K's own syntax has no `->` (or
  any pointer syntax at all).
- **A class value can never be a function/method parameter or return
  type, or the whole right- or left-hand side of an assignment.** This
  isn't a K-specific restriction - rcc's own IR has no by-value struct
  calling convention (`IRBuilder.cpp`'s `rejectIncompleteByValue`:
  "only a pointer to a struct/union is allowed in either position").
  An array of a class type is fine (it's passed as a pointer, same as
  any other array parameter); so is a class-typed *field* of another
  class (ordinary composition, not a by-value call/return/assignment).
- **A method call's receiver** (`b.method(...)`) needs its own address
  to pass as that hidden `this` argument. rcc's own `&` only takes the
  address of a plain variable or array element (`IRBuilder.cpp`'s
  `buildAddressableOperand`), so a method call's receiver is
  restricted to exactly those two shapes, plus `this` itself (already
  a pointer - passed straight through). `b.method()` and
  `arr[i].method()` work; `a.b.method()` (calling a method through a
  field) doesn't - restructure as a method on `a` that calls through
  to its own field itself, or hold a local of the field's value first.
  Plain field *reads/writes* (not method calls) aren't under this
  restriction and chain arbitrarily deep (`a.b.c = x` is fine).

## Declaration order

A `.k` file's own top-level order never matters: every class is
registered as a template before anything is resolved, then
`buildEntryPoint` instantiates `Application` (building its fields and
every method's *signature*, queuing the method bodies themselves
rather than lowering them immediately) and drains that queue -
itself possibly queuing more classes, the first time one is named
from inside a method body - until nothing instantiated anywhere still
has an un-lowered method body. A method may call another defined
later in the same class (or later in the file); a class may be used
before its own declaration.
