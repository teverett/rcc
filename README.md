[![CI](https://github.com/teverett/rcc/actions/workflows/ci.yml/badge.svg)](https://github.com/teverett/rcc/actions/workflows/ci.yml)
[![Platform Tests](https://github.com/teverett/rcc/actions/workflows/platformtests.yml/badge.svg)](https://github.com/teverett/rcc/actions/workflows/platformtests.yml)

# rcc

`rcc` (the **r**etargetable **C** **c**ompiler) is a compiler and
linker for a small subset of C, targeting real retro hardware through
pluggable backends. Three targets can also
produce real, runnable hosted-OS executables - `i386-linux` (ELF),
`i386-windows` (PE), and `armv8a-macos` (Mach-O) - linked entirely by
rcc itself, with no external linker invoked. See
[`docs/using.md`](docs/using.md) for the `--target=<target>-<host>`
triple syntax and `--list-platforms`.

# platforms

Supported `--target` values: `pdp1`, `pdp7`, `8086`/`8088`/`8086-dos`, `i286`/`i286-dos`, `6502`/`65c02`/`w65816`, `atari2600`, `2a03`, `5200`,
`68000`, `68010`, `68010-sun2`, `68000-amiga`, `mc68328`, `msp430x`, `pdp11`, `z8000`, `cp1610`/`cp1610-intv`, `pdp10`, `stm8`, `m16c`/`m30626fjpfp`, `m32c`, `r32c`, `8080`, `z80`/`z80-coleco`/`z80-gamegear`/`z80-sms`/`z80-msx`/`z80-msx2`/`z80-kaypro`/`z80-sordm5`/`z80-mtx`/`z80-lynx`/`z80-einstein`/`z80-zx81`, `z180`, `sm83-gameboy`, `6809`/`6809-vectrex`, `tms9900`, `8008`,
`8051`/`8052`/`8031`/`8032`, `pic16`, `pic18`, `stm32`, `i386`/`i386-pcbios`, `i486`, `i586`,
`armv7a`, `armv8a`, `cortex-m3`/`cortex-m4`/`cortex-m7`/`cortex-m33`,
`r10000`/`r4000`, `riscv32`, `riscv64`, `powerpc`, `sparc`,
`vax-KA780` (and 32 other VAX model-number aliases - see `docs/platforms.md`), `ns32k`, `avr`, `alpha`, `saturn`,
`tms320c6713`, `parrotvm`, `vex`, `moarvm`, `esp8266` — see
[`docs/platforms.md`](docs/platforms.md) for what each target's real
hardware is and how it's tested.

## Language

A small subset of C: `char`/`short`/`int`/`long`/`long long`, each
signed or unsigned, pointers (`T*`, with real pointee-typed arithmetic
and dereference), arrays, casts, `sizeof`, and a narrower form of
`struct` (see `docs/language.md`'s own "Structs" section). A function's
return type can also be `void` (no other use of `void` - no `void*`,
no `void` parameter - is supported), and a narrower form of `enum`
(see `docs/language.md`'s own "Enums" section). String literals
(`"like this"`) are supported - each one lowers to the address of an
anonymous, NUL-terminated `char` array holding its decoded bytes, the
same as a hand-declared `char` array would. A text-level preprocessor
handles `#include`, object-like `#define`/`#undef`, and `#ifdef`/
`#ifndef`/`#if`/`#else`/`#elif`/`#endif`, function-like and variadic
macros, stringizing, and token pasting. No unions/typedefs, no
floats.

Three further source languages are chosen by file extension and lower
onto the same AST/IR/codegen pipeline as the C frontend: a
line-numbered BASIC dialect (`.bas`, see
[`docs/basic-language.md`](docs/basic-language.md)), a Pascal
subset (`.pas`, see
[`docs/pascal-language.md`](docs/pascal-language.md)), and K, a small
C-family, object-oriented language with generics (`.k`, see
[`docs/k-language.md`](docs/k-language.md)).

## Documentation

- The language subset itself (types, pointers, casts, `sizeof`,
  string/char literals), its deliberate scope/limitations, bitwise
  operators, `@addr` placement, `asm { ... }`, the preprocessor, and
  rcc's own COFF object format: see
  [`docs/language.md`](docs/language.md).
- The BASIC frontend: see [`docs/basic-language.md`](docs/basic-language.md).
- The Pascal frontend: see [`docs/pascal-language.md`](docs/pascal-language.md).
- The K frontend: see [`docs/k-language.md`](docs/k-language.md).
- Supported platforms/backends: see
  [`docs/platforms.md`](docs/platforms.md).
- Building rcc from source: see
  [`docs/building.md`](docs/building.md).
- Command-line switches (compile mode and link mode): see
  [`docs/using.md`](docs/using.md).
- `--optimize`'s IR-to-IR optimizer pipeline: see
  [`docs/optimization.md`](docs/optimization.md).
- The IR text format (`--dump-ir`'s output, and what every compile
  internally re-derives and self-checks regardless of `--dump-ir`):
  see [`docs/ir.md`](docs/ir.md).
- The shared assembly format every backend's own in-process
  assembler parses (`--format=asm`'s output, `--dump-asm`'s files):
  see [`docs/asm.md`](docs/asm.md).
- `--debug-map`'s lightweight symbol/line debug format, supported by
  nearly every backend (`parrotvm` and `moarvm` are the exceptions):
  see [`docs/debug-map.md`](docs/debug-map.md).
