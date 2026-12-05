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
  onto `GlobalVar`/`LocalDecl` exactly like C's own.
- **Classes, including generics**: `class Box<T> { T value; T get()
  {...} void set(T v) {...} };`, instantiated as `Box<int32>`. A class
  has member data and methods (`this` inside a method); no
  inheritance, constructors, or access specifiers. See "Classes and
  generics" below for how this lowers - AST.h has no concept of either
  on its own.
- **Functions, `if`/`else`, `return`**, and the usual expression
  operators at C precedence (including `sizeof`, a cast, `?:`, and the
  ten compound-assignment operators) - all lower onto their existing
  AST.h counterpart unchanged.

## Scope: out

Preprocessor, `typedef`, `struct`/`union`/`enum` (classes cover the
"named aggregate" need), `char`/string literals, inheritance,
constructors, access specifiers, floats, function pointers, `switch`,
`goto`, initializer lists, and **loops of any kind** (`while`/`for`/
`do` aren't in the grammar at all - a loop has to be written as
recursion).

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
