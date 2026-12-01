# The assembly format

rcc's backends share one textual assembly grammar,
`grammar/rccasm/RccAsm.g4` — not a general-purpose assembly syntax, but
exactly the shape every rcc backend's own in-process assembler ever
needs to parse: no macros, no section directives, nothing beyond what
rcc's own codegen is ever observed to emit. Each backend emits its own
dialect of this shared syntax (different mnemonics, different operand
conventions) and interprets the parsed operand list according to its
own target's real semantics. The exceptions are **68000** and
**mc68328**, whose shared 68000 assembler
(`src/codegen/m68k/M68kAssembler.cpp`, which
`src/codegen/mc68328/MC68328Assembler.cpp` wraps) parses standard
Motorola syntax itself (`move.l #5,(a0)+`, `4(a0,d1.w)`, `label(pc)`,
`movem.l d0-d3/a2,-(sp)`), which the shared grammar can't express.
**parrotvm** emits PIR, which `parrot` compiles itself; its `asm { }`
lines are Parrot op instructions checked against Parrot's core op table
by `src/codegen/parrotvm/ParrotVmAsm.cpp` rather than parsed with this
grammar (see its entry in `docs/platforms.md`).

This is what `--format=asm` (compile mode's default output) writes,
and what `--dump-asm` additionally saves to `build/<name><ext>` - see
`docs/using.md`'s own `--dump-asm` row for every target's own
extension.

## Shape

```
line       : label* '||'? predicate? statement? NEWLINE
predicate  : '[' '!'? IDENT ']'
label      : IDENT ':'
statement  : IDENT '=' expr                                   // assignStmt
           | 'times' '(' expr ')' (IDENT | NUMBER) operand*   // timesStmt
           | (IDENT | NUMBER) ','? operand*                   // instrStmt
operand    : IDENT? '[' expr ']' | IDENT? memRef | IDENT? IDENT ':' IDENT | expr
memRef     : '*' ('++' | '--' | '+' | '-')? IDENT ('++' | '--')? ('[' expr ']' | '(' expr ')')?
expr       : syllable syllable*
syllable   : ('+' | '-')? atom
atom       : IDENT | NUMBER | '(' expr ')'
```

- A bracketed memory operand may carry a leading bare size word
  (`byte`/`word`, e.g. i386's `mov byte [ebp-4],al`) distinguishing how
  many bytes it addresses from the register operand's own width;
  purely additive syntax, unused by any target with no
  narrower-than-native-int load/store.

- Exactly one statement per physical line — a multi-word data
  declaration is just several consecutive lines, never a `;`-joined
  multi-statement line.
- `;` starts a comment (matching NASM's convention, used on both
  targets), runs to end of line, and is otherwise never special.
- An `IDENT` may end in one `/letters` suffix, an instruction qualifier
  (Alpha's `addt/sud`, `addq/v`); `/` is not otherwise part of the grammar.
- An `IDENT` may end in one `'`, which names the Z80's alternate register
  set (`ex af, af'`); `'` is not otherwise part of the grammar.
- TMS320C6713 adds TI's C6000 forms: a `||` parallel bar and a `[B0]`/`[!A1]`
  predicate before the statement, `*`-prefixed memory operands (`*B4`,
  `*+B4[2]`, `*B4++[A1]`, `*+B14(8)`), `A1:A0` register pairs, and a
  functional unit word (`.L2`, `.D1`) in the leading-word slot before the
  first operand. A `*` that doesn't directly follow an identifier is a
  token of its own; no other target uses these.
- A memory operand may carry an 8086 segment override before or inside its
  brackets (`es:[bx]`, `[es:bx]`), and an operand may be a far
  `segment:offset` address (`jmp 0xF000:0xFFF0`); a pair of plain
  identifiers around the colon parses as the `A1:A0` register-pair form,
  which the 8086 reads as a far address.
- An `IDENT` may start with `%`, for SPARC's register and operator names
  (`%o0`, `%fsr`, `%hi`).
- A comma may follow the mnemonic directly: SPARC's annulled branch
  `ba,a target` parses as a leading comma before an operand whose first
  syllable is `a`. Every other target sees the same operand list either way.
- `NUMBER` is decimal, pdp7-style octal (a leading `0`, e.g. its
  `ion`/`iof` literal instruction words), or 8086-style hex (`0x1000`).
- `times (COUNT) mnemonic operand, ...` is NASM's repeat-prefix
  (used for the 8086 backend's `@addr` placement padding, e.g.
  `times (0x2000-($-$$)) db 0`). It needs its own parens around `count`
  because `expr` is otherwise unbounded: with no required separator
  between `count` and `mnemonic`, a bare trailing identifier is
  syntactically indistinguishable from the following mnemonic, and
  the closing `)` is what tells the parser where `count` ends.

## Per-target semantics

The grammar only captures the shared shape; what a parsed statement
*means* is entirely up to each backend's own semantic layer. Every
target in `docs/platforms.md` except 68000, mc68328, pdp11, the VAX family, the 8051 family,
parrotvm and stm8
shares this exact grammar and parses against it with its own in-process assembler
(`src/codegen/<target>/<Target>Assembler.cpp`) - what differs is only
how each one interprets a parsed mnemonic/operand list. (The excepted targets' assemblers read
their vendor's own syntax line by line instead - stm8's is ST's, with `#` immediates, `(off,x)`
indexing and `[ptr.w]` indirection, and the VAX's is VAX MACRO's, with `#`, `@`, `(Rn)+` and
`S^`/`B^`-style mode prefixes, none of which this grammar can express - and report an `asm { }`
block's errors against its C source line themselves.) Two genuinely
different interpretation styles exist, and every target follows one
or the other:

- **pdp7** and **pdp1** — the outliers: every syllable of every operand,
  plus the mnemonic token itself, OR-combine (or `+`/`-` combine, if
  signed) into one 18-bit expression value, matching real PDP-7
  assembly: an "opcode" there is just a symbol whose value happens to
  be an instruction's bit pattern, indistinguishable at the syntax
  level from any other symbol. An unsigned (no leading `+`/`-`)
  syllable ORs with whatever came before it in the same operand (e.g.
  `jmp i F3` is one operand made of two syllables, `i` and `F3`, OR'd
  together). Both check the combination: the first syllable names the
  instruction, `i` may appear anywhere (only on memory-reference
  instructions), and further mnemonics combine only within their own
  group. On pdp1, skip-group and operate-group members combine, `szf`/
  `szs`/`clf`/`stf` and the shift mnemonics take one number (a flag or
  switch 1-7, or a step count 1-9), and an address must fit 12 bits. On
  pdp7, operate-group members combine under the handbook's rotate and
  skip-sense rules, EAE setup members combine with one EAE command, EAE
  shifts take a step count 0-077, and an address must fit 13 bits.
- **every other target** — the mnemonic selects a real target
  instruction and each comma-separated operand is a separate,
  structurally distinct argument to it, the same "ordinary NASM
  semantics" **8086**/**8088** established first: multi-syllable
  `expr` is only ever used for `+`/`-` arithmetic (`label+bx`,
  `510-($-$$)`), never pdp7's "unsigned means OR" default; alpha
  also reads a trailing unsigned `(reg)` syllable as a base register
  (`8(sp)`, `sym(t1)`); armv7a reads a leading unsigned shift word as a
  shift operand (`lsl 3`, `ror r4`, `rrx`), signed registers inside
  brackets as index registers (`[r1-r2 lsl 2]`), `rA-rB` in a register
  list as a range, and the words `wb`, `user` and `option` in place of
  UAL's `!`, `^` and `{option}`; cortex-m3 and stm32 (same assembler) read the same shift words,
  bracketed offsets (`[r1+r2 lsl 2]`), register ranges and `wb`/`option`
  words, plus a `.w`/`.n` mnemonic suffix selecting the 32-bit or 16-bit
  Thumb encoding and a bare condition name after `it`/`ite`/...; armv8a likewise reads a leading
  unsigned shift or extend word as a modifier operand (`lsl 12`,
  `uxtw 2`), `[xn+xm lsl 3]`/`[xn+wm sxtw]` as register offsets, `wb`
  in place of A64's `!`, and bare condition, barrier, prefetch and
  system-register names (`eq`, `ish`, `pldl1keep`, `tpidr_el0`); m16c
  reads a format specifier after the size (`mov.w:q`, `bset:s`), which the
  grammar lexes as a label (`mov.w:`) followed by a one-letter mnemonic, so
  M16cAssembler.cpp rejoins the two when the label is an M16C mnemonic,
  and reads bracketed `[a0+n]`/`[sb+n]`/`[fb-n]`/`[sp+n]` as its
  register-relative modes and a bracketed number as an absolute address. pdp10 reads a trailing
  unsigned `(x)` syllable as an index register (`0100(3)`), a leading `i`
  word as the indirect bit (MACRO-10's `@`), and `[x+y]` as index plus
  displacement. See each
  target's own `<Target>Codegen.h` header comment (linked from its
  own entry in `docs/platforms.md`) for the real mnemonics/operand
  conventions it actually emits - register model, branch-range or
  immediate-width workarounds, Harvard code/data split, and so on all
  vary by target, but the grammar-level interpretation style doesn't.

This grammar is deliberately not
`../../pdp-assembler/grammar/Pdp7.g4` (the historical `as.s`/`as7`
grammar, which handles real kernel sources with packed-char literals,
numeric relative labels, `@local` directives, and `"`-comments) — this
one is rcc's own, much narrower, and uses `;` for comments on every
target rather than inventing a third convention.

## Where it's used

- `grammar/rccasm/RccAsm.g4` is the single source grammar (lexer + parser
  combined); generated code lives in `src/generated/` and is checked
  into git (see `docs/building.md` for the regeneration workflow).
- Every backend's own `src/codegen/<target>/<Target>Assembler.cpp`
  (e.g. `src/codegen/pdp7/Pdp7Assembler.cpp`,
  `src/codegen/x86_8086/I8086Assembler.cpp`,
  `src/codegen/sparc/SparcAssembler.cpp`) parses against this grammar
  and then interprets the result per its own target semantics, as
  above - see `docs/platforms.md` for the full target list.
