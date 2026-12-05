# The rcc K frontend

This is the language-level reference for rcc's K frontend
(`src/frontend/k/KFrontend.h`/`.cpp`, built from
`grammar/k/KLexer.g4`/`KParser.g4` via ANTLR): a `.k` source file
lowers to the same `rcc::AST` (`src/ast/AST.h`) the C/BASIC/Pascal
frontends build, and from there onto the same language-independent
`ir::Program`, optimizers, and every target `Codegen` - see
`src/frontend/Frontend.h`. K is a small C-family, object-oriented
language with generics - its syntax derives from C but it's a
language of its own, not a C subset.

## Scope: in

- **Types**: `int8`/`int16`/`int32`/`int64` (always signed - no
  `unsigned`), mapping onto `Char`/`Short`/`Int`/`Long`
  (`src/Type.h`) by rank; actual storage width is target-defined, the
  same as C's own `int`/`long` sizing on this project's more exotic
  (word-addressed, non-8-bit-byte) targets. `void` is a function
  return type only, or an explicit empty parameter list (`f(void)`).
- **Globals, locals, one-dimensional arrays** (`T name[N];`) - lower
  onto `GlobalVar`/`LocalDecl` exactly like C's own. **Unlike C, every
  scalar or array declaration needs an initializer**: `int8 x = 0;`
  and `int32 a[3] = [1, 2, 3];` are valid, `int8 x;` and `int32 a[3];`
  are each a compile error - K has no constructors, so this is the
  only thing standing between a class's own field (a `len` counter,
  say) and starting out as uninitialized stack/BSS garbage; making it
  mandatory turns "forgot to initialize the counter" from a runtime
  bug into a compile error. See "Static arrays" below for the array
  form. A class-typed declaration (scalar or array) is exempt from
  this rule, in exchange for never being allowed an initializer at all
  - there's no literal/constructor syntax in K to write a class value
  with, so there's nothing a class-typed declaration *could* put in
  one; it's left exactly as uninitialized as a scalar would be without
  this rule, just with no way to ask for anything else.
- **Classes, including generics**: `class Box<T> { T value = 0; T
  get() {...} void set(T v) {...} };`, instantiated as `Box<int32>`. A
  class has member data and methods (`this` inside a method); no
  inheritance, constructors, or access specifiers - a scalar field's
  own initializer (mandatory, same as a variable's - see "Class field
  defaults") is the closest thing to one. See "Classes and generics"
  below for how this lowers - AST.h has no concept of either on its
  own.
- **Functions, `if`/`else`, `return`**, and the usual expression
  operators at C precedence (including `sizeof`, a cast, `?:`, and the
  ten compound-assignment operators) - all lower onto their existing
  AST.h counterpart unchanged.

## Scope: out

Preprocessor, `typedef`, `struct`/`union`/`enum` (classes cover the
"named aggregate" need), `char`/string literals, inheritance,
constructors, access specifiers, floats, function pointers, `switch`,
`goto`, and **loops of any kind** (`while`/`for`/`do` aren't in the
grammar at all - a loop has to be written as recursion). A general
initializer list (any form besides a scalar's own plain expression, or
an array's own `[v0, v1, ...]` - see "Static arrays") is still out:
there's no way to initialize a class's fields at its own declaration
site, and no nested-array/multi-dimensional form either, since K's
arrays are one-dimensional only.

## Static arrays

A scalar or array declaration (global or local) needs an initializer
- see "Scope: in" - and an array's own form is a literal element list,
`T name[N] = [v0, v1, ..., v(N-1)];`, exactly `N` elements (`N` the
declarator's own compile-time constant size), each itself a
compile-time constant (an integer literal, optionally negated/
complemented - the same restriction a plain scalar global's own
initializer already has, via `KFrontend.cpp`'s `evalConstInt` - a
*local* array's elements are compile-time constants too, even though a
local scalar's own initializer can be a full runtime expression,
because `AST.h`'s `ArrayInitElem` has no slot for one). Lowers onto
`GlobalVar`/`LocalDecl`'s existing `arrayInit` field, the same one a
dispatch-table-style function-pointer array initializer already uses
in C - nothing new needed anywhere past `KFrontend.cpp`.

An array of a *class* type is exempt from needing one (same reasoning
as a bare class-typed scalar - see "Scope: in"): there's no literal
syntax for a class value to put in the list, so `Counter cs[3];` (no
`=` at all) is the only legal way to declare one, and giving it an
initializer of any kind is a compile error.

## Class field defaults

A scalar class field needs an initializer too, same rule and same
reasoning as a variable's own (see "Scope: in") - `int32 n = 0;` is
required, `int32 n;` is a compile error - and for the very reason that
rule exists in the first place: K has no constructors, so without it
a class's own counter-like field (`len`, say) starts out as whichever
stack/BSS garbage happened to be there, the same way an uninitialized
local already would without the rule. The field's own initializer
doubles as its *default value*: declaring a local of that class type
(or an element of a local array of one) synthesizes `name.field =
value;` for every scalar field right after it, unrolled once per
element for an array (always a compile-time-constant size, so no real
loop - which K has none of - is needed). This is the only thing
standing in for a constructor.

```
class Counter {
    int32 n = 0;
    void bump() { this.n = this.n + 1; }
};
int32 main() {
    Counter c;       // c.n == 0, no explicit assignment needed
    Counter cs[3];   // cs[0].n == cs[1].n == cs[2].n == 0
    c.bump();
    return c.n;      // 1
}
```

Two kinds of field are exempt from needing one, in exchange for never
being allowed one either (same shape as the top-level array/
class-typed exemptions above): an **array field** (no array-of-struct
or array-of-scalar literal syntax, and `AST.h`'s `StructMemberDecl`
has nowhere to hold one anyway) and a **class-typed field** (ordinary
composition - no literal syntax for a class value). Giving either one
an initializer is a compile error, same message shape as a class-typed
variable's own.

A **global** of a class type can't actually have its defaults
*applied* - K has no way to run initialization code before `main()`
(no constructors, no crt0-style init-array hook; see `docs/using.md`'s
own "TLS, static constructors, ... are rejected"). An uninitialized
global is zero-filled regardless (the usual BSS convention), which
already matches a default of `0`, so this is only ever actually
reachable - and rejected - when the class has a *non-zero* default for
some field: declaring a global of that type is then a compile error
(`KFrontend.cpp`'s `checkGlobalClassDefaultsAreZero`), pointing at
using a local instead.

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
registered as a template before anything is resolved, then every free
function's signature and every global's type (an instantiation named
here only builds its struct and its methods' *signatures*, queuing the
method bodies themselves), then the queued method bodies are drained
(itself possibly queuing more classes, the first time one is named
from inside a method body), then every free function's own body, then
the queue is drained once more to catch any instantiation first named
inside a function body. A function may call another defined later in
the same file; a class may be used before its own declaration.
