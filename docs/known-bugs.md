# Known bugs

Defects that are understood but not yet fixed. Each entry gives the
affected code, the trigger, and the wrong behavior.

## A compound assignment converts its right-hand side to the left-hand side's type before the operation

Discovered 2026-11-29 while auditing the `8051` backend. `IRBuilder.cpp`'s `buildCompoundRhs()`
wraps `x op= y`'s `y` in a Convert to `x`'s type, instead of computing `x op y` in the usual
arithmetic conversion type and converting only the result. When `y` doesn't fit `x`'s type the
value itself changes before the operation: `unsigned char uc = 200; uc /= -2;` divides 200 by
254 and leaves 0 (C requires 200 / -2 = -100, stored as 156) - confirmed on `--target=8051` and
`--target=8080`. A backend that picks signed or unsigned division from the IR node's type alone
also gets `int i = -6; i /= 2u;` wrong (C divides unsigned: 32765 with 16-bit `int`);
`MCS51Codegen.cpp`, `PIC16Codegen.cpp`, `PIC18Codegen.cpp`, `PowerPCCodegen.cpp`,
`SaturnCodegen.cpp`, `SparcCodegen.cpp`, `STM32Codegen.cpp`, `STM8Codegen.cpp`,
`Tms320C6713Codegen.cpp`, `VaxCodegen.cpp`, `I8086Codegen.cpp` and `Z80Codegen.cpp` look through the Convert for that, but
can't recover a value the conversion already truncated. Affects every target.

## `~` on a `long` complements only its high word on `pdp11`

Logged 2026-11-30 while auditing the `8086` backend. On `--target=pdp11`, `long a = 5; long c =
~a;` leaves `c` as `-65531` (0xFFFF0005) instead of `-6`: the low word of the operand is not
complemented. Found by running `tests/8086/long_unary_no_mutation.c`'s checks on other targets;
not root-caused in `Pdp11Codegen.cpp` and not fixed.

## A packed struct can land at a misaligned address on `sparc`

Logged 2026-11-30 while auditing the `sparc` backend. The same layout gap as the `mips`/`r10000`
entry below: nothing pads a `@packed` struct's frame offset or array stride up to the alignment
of its widest member, and `SparcCodegen.cpp` accesses each member with one plain `ld`/`st`/
`lduh`/`sth`, so an `int` member at a non-multiple-of-4 address raises SPARC's
mem_address_not_aligned trap. `tests/struct_packed_basic.c` and `tests/struct_packed_array.c`
(element 1 of `struct Mixed @packed { int b; char a; char c; }` starts at byte 6) both stop with
that trap under `qemu-system-sparc`; both are skip-listed for `sparc` in `tests/run_tests.sh`'s
`is_known_unsupported()`.

## A packed struct can land at a misaligned address on `tms320c6713`

Logged 2026-11-30 while auditing the `tms320c6713` backend. The same layout gap as the `sparc`
entry above: nothing pads a `@packed` struct's frame offset or array stride up to the alignment
of its widest member, and `Tms320C6713Codegen.cpp` accesses an `int` member with one `LDW`/`STW`,
whose address SPRU733A requires to be word-aligned. `tests/struct_packed_basic.c` and
`tests/struct_packed_array.c` put such a member at a non-multiple-of-4 address;
`tests/tms320c6713_sim.py` stops on the misaligned access instead of guessing what the hardware
returns. Both are skip-listed for `tms320c6713` in `tests/run_tests.sh`'s
`is_known_unsupported()`.

## `pic16` calls that overflow the 32-byte software stack silently corrupt globals

Logged 2026-11-30 while auditing the `pic16` backend. Every Local/Param frame lives on `SSTACK`,
a fixed 32-byte block (`kPIC16SStackSize` in `PIC16Assembler.h`) right below the globals, and
neither `emitPrologue()` nor `pushCell2()` in `PIC16Codegen.cpp` checks `SP` against its end. A
call chain well within the 8-level hardware stack can still outgrow it: `int g = 5; int f(int n)
{ int a = n; int b = n; int c = n; if (n == 0) return g; return f(n - 1) + a + b + c - 3 * n; }`
with `main` returning `f(5) * 100 + g` gives -13824 on gpsim instead of 505, because the deeper
frames overwrite `g` and each other. Calls nested more than 8 deep also overflow the hardware
return-address stack, which wraps silently on real PIC16 silicon (`tests/recursion.c` never
reaches its halt loop); that one is a hardware limit, but nothing reports it either.

## `pic18` calls that overflow the 48-byte frame stack silently corrupt globals

Logged 2026-11-30 while auditing the `pic18` backend. Every Local/Param frame lives on `FSTACK`,
a fixed 48-byte block (`kFrameStackBytes` in `PIC18Codegen.cpp`) right below the globals, and
neither `emitPrologue()` nor the call sequence in `PIC18Codegen.cpp` checks the new frame against
its end. `int g = 5; int f(int n) { int a = n; int b = n; int c = n; if (n == 0) return g; return
f(n - 1) + a + b + c - 3 * n; }` with `main` returning `f(5) * 100 + g` gives 0 on gpsim's
PIC18F2420 instead of 505 (each level takes 9 bytes, so the sixth overruns into `g`); `f(2)` gives
the right 505. A call chain deeper than the 31-level hardware return stack instead resets the chip
(the erased configuration sets `STVREN`) and restarts the program, which nothing reports either
(a 40-deep recursion of a function with no parameters or locals does this on gpsim; 25 deep runs).

## `pdp1` `unsigned int` values from 2^17 to 2^18-1 divide and convert as negative numbers

Logged 2026-11-30 while auditing the `pdp1` backend. `Pdp1Codegen.cpp` keeps every value in the
machine's one's-complement form, so an `unsigned int` whose bit 17 is set is treated as a negative
magnitude by the divide routine: `u = 0377777; u = u + 1; u / 2u` doesn't give 0200000. Converting
a negative `int` to `unsigned` keeps its one's-complement bits instead of adding 2^18
(`(unsigned)-8` stores 0777767, not 0777770). Decimal literals of 2^17 and above are `long`,
which this backend rejects, so a program reaches this range only through arithmetic or
conversion. `tests/types_shift_signedness.c`, `tests/unsigned_compound_div.c`,
`tests/unsigned_div_edges.c` and `tests/unsigned_div_mod.c` are skipped on `pdp1` in
`tests/run_tests.sh` for this reason.

## `6502`'s assembler silently mis-relocates some hand-written asm under separate compilation

Discovered 2026-11-29 while auditing the `65c02` backend, whose assembler had the same defects
(fixed there). In object mode (`--format=coff`/`elf`/...), `src/codegen/m6502/M6502Assembler.cpp`
emits no relocation and no error for: a branch (`beq`/`bne`/...) to an external symbol (the
displacement is computed against 0); a label of the same object, or an external symbol, used as
a zero-page operand (`ldaind`/`staind`); a label difference such as `ldai L2-L1` (it gets a
`..` base-shift relocation, so the constant is shifted by the object's base); a second external
symbol in one expression (only the last one is relocated); and `ldai_hi`/`ldxi_hi`/`ldyi_hi` of
a label plus a non-page-multiple offset (the low byte's carry into the high byte is lost). It
also accepts a label defined twice, keeping the second address. Code M6502Codegen.cpp generates
never uses these forms; only an `asm { }` block can.

## Most in-process assemblers crash on an operand shape that belongs to another target

Logged 2026-11-30 while auditing the `z80` backend. The shared grammar (`grammar/rccasm/RccAsm.g4`)
accepts TMS320C6713's `*reg` memory operands and the 8086's `a:b` pair/far-address operands for
every target, so an `asm { }` block containing one passes the C-level syntax check, but each
assembler's operand builder then reads the operand's plain expression, which is null for those
shapes, and rcc dies with SIGSEGV instead of reporting an error. `asm { nop *b }` or
`asm { nop a:b }` crashes `--target=` 2a03, 5200, 6502, 65c02, 6809, 6809-vectrex, 8008, 8080,
alpha, armv7a, armv8a, atari2600, avr, cortex-m3/m4/m7, cp1610, cp1610-intv, i386, i486, i586,
m16c, m30626fjpfp, m32c, pdp10, powerpc, r4000, r10000, r32c, riscv32, riscv64, saturn, sparc,
stm32, tms9900 and z8000 (each `--format=raw`). `Z80Assembler.cpp`'s `buildOperand()` rejects
these shapes with an error naming the operand; the others need the same check.

## `--target=8080` divides signed values unsigned in `/=`/`%=`, and mis-evaluates some `long` shifts

Logged 2026-11-30 while auditing the `z80` backend, whose code generator had the same three
defects (fixed there). In `src/codegen/i8080/I8080Codegen.cpp`:
`genCompoundOp()` implements `/=` and `%=` with an unsigned repeated-subtraction loop whatever
the operand types, so `int i = -7; i /= 2;` leaves 32764 instead of -3. `genWideShift()` pops the
value being shifted into the `wa*` cells before evaluating the shift count, so a count whose own
evaluation uses those cells (`v << (int)w` with `w` a `long`, or a call that does `long`
arithmetic) overwrites it: `long a = 5, b = 2; a << (int)b` gives 8, not 20. And a shift count
whose type is `long`/`long long` (`int a = 5; long b = 3; a << b`) is read from the `ac` cell,
which the wide count never wrote, while its words stay on the stack: the result is wrong (96 for
this example) and the stack is left unbalanced. `tests/z80/compound_divmod_signed.c`,
`tests/z80/wide_shift_count_nested.c` and `tests/z80/shift_by_wide_count.c` show the expected
results.

## `tests/arm/asm_errors/comma_inside_brackets.c` and `tests/arm64/asm_errors/comma_inside_brackets.c` expect an ANTLR message the parser no longer gives

Logged 2026-11-30 while auditing the `z80` backend. Both files expect `syntax error at column 20:
missing ']' at ','`, but the shared asm parser reports `no viable alternative at input 'r1,'`
(`'x1,'` on arm64) for the same line and column, so `tests/run_arm_asm_tests.sh` and
`tests/run_arm64_asm_tests.sh` fail and `make test` stops there. The block is still rejected with
the right line number; only ANTLR's wording differs, and it is the same with the lexer generated
before the `z80` audit's grammar change, so the grammar's operand alternatives as they stand in the
working tree produce it.

## `tests/optimize_local_array_init_chain.c` and `tests/optimize_local_array_init_global_ref.c` return 0 on `m16c`; `tests/run_parrotvm_tests.sh`'s `dump_asm` case can't compile

Logged 2026-11-30 while running the full `make test` for the `z80` audit. `tests/run_tests.sh
--target=m16c` reports `expected 7, got 0` and `expected 9, got 0` for those two files (both pass
on `z80`). `tests/run_parrotvm_tests.sh`'s `dump_asm` case fails with `--out=build/prog.pir is
the file --dump-asm writes; choose another output path`, the collision check
`tests/dump_output_collision_test.py` covers, so the script's own command line needs a different
`--out`. Neither is root-caused.

## Two of the runtime test scripts `make test` lists can't run

Discovered 2026-11-29 while running the full suite for the `i8080` audit.
`tests/run_atari5200_tests.sh` and `tests/run_ti994a_rt_tests.sh` lack the executable bit
(`make test` invokes them as `./tests/...`, which fails with "Permission denied"), and
`tests/run_ti994a_rt_tests.sh` itself fails: it calls `ti_key_select_column()`/`ti_key_row()`/
`ti_any_key_down()`, which `src/rt/ti994a/` doesn't define, so its link fails with `undefined
symbol 'fn_ti_key_select_column'`.

## `--target=8008 --link --format=raw` skips the 0x3C00 fixed-RAM image-size check that single-file `--format=raw` applies

Discovered 2026-11-29 while auditing the `i8008` backend for instruction completeness. A
single-file `--format=raw` build on the `8008` target now rejects an image that reaches the
0x3C00 boundary where the chip's fixed RAM cells (stack/frame bookkeping) start, but the same
check isn't applied when the image comes from `--link`'ing multiple object files: a multi-object
8008 program can link to an image past 0x3C00 and silently corrupt the fixed RAM area at load
time instead of getting a build-time error.

## `tests/run_link_tests.sh --target=avr`'s `static_linkage` case links a global's initializer wrong when the global is defined in a different object file than `main`

Discovered 2026-11-29 while auditing the `avr` backend for instruction completeness. A global
variable declared with an initializer in an object file other than the one containing `main`
never actually receives that initial value in the linked image: `static_linkage` expects `112`
and gets `111`. `AVRCodegen.h`'s own header comment already documents the underlying limitation
(the per-object data-initialization code AVR codegen emits only runs for globals defined in the
same translation unit it also emits `main`'s startup code into), but the bug was never logged
here. This is pre-existing - not introduced by the instruction-completeness work - and reproduces
identically before and after that work (byte-identical linked images either way).

## `tests/run_pcbios_tests.sh` fails every test under CI's Linux `dosbox-x`, but all pass locally under a current Homebrew `dosbox-x` on macOS

Discovered 2026-11-27 from a GitHub Actions `platformtests.yml` run on `1cb55b8` (the
"upgrade PC bios" commit): every one of `tests/run_pcbios_tests.sh`'s 17 checks FAILed with
`(missing - program crashed or never reached the write)` (the script's own `read_byte()`
placeholder for "the test program's `.com` never wrote the file it was supposed to"), while
`examples/8086-pcxt`'s own `test.py`-based check - built from the exact same `pcbios.c`/`msdos.c`,
run immediately before it in the same job, via the same `dosbox-x -c ... -fastlaunch -nogui
-nomenu` invocation shape - PASSed. Running `tests/run_pcbios_tests.sh build/bin/rcc` locally on
macOS (Homebrew `dosbox-x` 2026.10.01) passes all 17 checks cleanly against the identical
committed `pcbios.c`/`msdos.c`/`run_pcbios_tests.sh` sources, so this isn't reproduced locally.

Not root-caused. The one concrete difference between the passing `test.py` program and every
failing `run_pcbios_tests.sh` program is that every `run_pcbios_tests.sh` test's own
`write_byte_helper_c` round-trips through `dos_create()`+`dos_buf_set()`+`dos_write()`+
`dos_close()`, while `test.py`'s `main.c` only calls `dos_create()` (no `dos_write()`) - so
`msdos.c`'s `dos_write()` (or something specific to the combination of a BIOS call from
`pcbios.c` immediately followed by an `INT 21h/40h` write) failing silently under whichever
`dosbox-x` build/version `platformtests.yml`'s `apt-get install dosbox-x` resolves to on that
runner, without reproducing under a newer/different `dosbox-x` build, is the leading theory - not
confirmed. `platformtests.yml` pins no `dosbox-x` version, so which exact build CI exercises
isn't nailed down yet either. Fixing this for real needs either the exact CI `dosbox-x` version
reproduced locally (or its stderr captured instead of discarded, in `tests/run_pcbios_tests.sh`'s
own `run_com()`) to see what actually happens on that build, or confirmation this is a
`dosbox-x`-version-specific defect worth pinning around.

Ubuntu's `noble` (24.04, what `ubuntu-latest` resolves to) carries exactly one `dosbox-x` build,
`2024.03.01+dfsg-1build2` - there's no older version left in the live archive to pin `apt-get
install dosbox-x=...` to for comparison (`jammy`/22.04 never packaged `dosbox-x` at all), and no
newer one without adding a mismatched later release's repo or a PPA.

`./tests/run_pcbios_tests.sh build/bin/rcc` is commented out of `platformtests.yml`'s own Linux
"Run example tests needing a target simulator" step in the meantime, so CI stays green rather
than reporting this as a `pcbios.c`/`msdos.c` regression - re-add it once this is root-caused.

## `tests/compound_assign_inc_dec_ternary.c` fails on `i8008`

Discovered 2026-11-26 while verifying `--debug-map`'s own regression
suite was clean after porting it to `i8008` - confirmed pre-existing and
unrelated to that work (`git show HEAD:...` on both `I8008Codegen.cpp`
and `I8008Assembler.cpp`, i.e. the original, unmodified files, reproduces
the identical failure). `// EXPECT: 1`; `tests/run_tests.sh
--target=8008`'s own `check_i8008()` reports `expected 1, got` with no
value at all (not a wrong-but-defined result the way the `avr`/`struct_nonpow2_array_stride.c`
entry below is) - consistent with the from-scratch 8008 simulator core
`check_i8008()` itself implements either timing out or reaching a state
it can't report a register value from, rather than the compiled program
computing a wrong answer. Not root-caused: which of the file's many
checks (compound-assign operators, pre/post-increment, pointer
arithmetic, nested ternaries) triggers it isn't isolated yet. Not in
`tests/run_tests.sh`'s `is_known_unsupported()` skip-list.

## PDP-7 leaf param binding's autoindex-register use is only safe under one caller's own current setup, not in general

Affects `src/codegen/pdp7/Pdp7Codegen.cpp`'s `emitLeafParamBinding()`:
every leaf function's own parameter-fetch prologue stages `__sp` into
PDP-7 hardware autoindex register 15 (decimal) and reads each param
through it in order (2 words/param instead of 5, via the register's
own auto-increment). This is sound only because, in UnixV0-C (the only
real user of this backend's leaf path at scale today), every call
chain that could be interrupted mid-prologue is reached either through
a real CAL-trap entry - which saves away every one of the user's own
autoindex registers (8-15) before any kernel C code runs, see that
project's own `src-assem/sys/s1_c_vectors.s` - or before any user
context exists at all (cold boot); and the clock interrupt handler
(`src-assem/sys/s7.s`'s `pibreak`) never itself references registers
8-15, confirmed directly, not assumed.

**The precondition this relies on**: nothing reachable from an
interrupt can call into `rcc`-compiled C code that ALSO uses this same
register for its own param-binding prologue while a different,
already-interrupted use of it is still in flight (one prologue's burst
getting clobbered mid-way by a second, nested one). Confirmed true
today only because UnixV0-C's own interrupt-reachable code
(`ttyrestart` and the rest of the `pibreak` chain) is still entirely
hand-written assembly, never ported to `src-c`. **If any
interrupt-reachable code is ever ported to C**, or if any other
project links PDP-7 C code where some caller's own register 8-15 isn't
guaranteed free across every call reachable from an interrupt, this
exact register reuse becomes unsafe again, the same way `pcc`'s own
`__addr` scratch cell once silently collided with this same register
range at `--base=0` (see UnixV0-C's own `dsktrans_data_break_self_overlap`
writeup). Re-verify this precondition before porting any further
interrupt-reachable code to C.

## No verified M32C simulator/emulator is wired into `tests/run_tests.sh`

Affects `tests/run_tests.sh`'s `check_m32c()`. No pip-installable Python M32C
core, qemu M32C target, or other emulator was found for this project, so
`check_m32c()` only compiles+assembles every `tests/*.c`/`tests/m32c/*.c`
file and reports a compile result - it never executes the output or checks
a test's own `// EXPECT: N` value. `--target=m32c` program correctness
(beyond "the compiler and assembler accept it") is unverified by this
project's own test suite.

## No verified R32C simulator/emulator is wired into `tests/run_tests.sh`

Affects `tests/run_tests.sh`'s `check_r32c()`. No pip-installable Python R32C
core, qemu R32C target, or other emulator was found for this project, so
`check_r32c()` only compiles+assembles every `tests/*.c`/`tests/r32c/*.c`
file and reports a compile result - it never executes the output or checks
a test's own `// EXPECT: N` value. `--target=r32c` program correctness
(beyond "the compiler and assembler accept it") is unverified by this
project's own test suite - same situation as the `m32c` entry just above,
whose codegen this backend's own `R32cCodegen.cpp` otherwise mirrors.

## `--target=parrotvm` output has never run on a real `parrot`

Affects `tests/run_tests.sh --target=parrotvm` and `tests/run_parrotvm_tests.sh`. Parrot's last
release (8.2.0) is no longer packaged, and building it from source was not available to this
project's test environment, so the generated PIR runs on `tests/parrot_pir_sim.py`, this
project's own interpreter for the PIR subset rcc emits. Its op semantics are taken from Parrot
8.2.0's `src/ops/*.ops` and its op-variant selection from IMCC's
`compilers/imcc/parser_util.c`, but IMCC itself (register allocation, PIR parsing of the `.sub`/
`.param`/`.local`/call syntax, the `new ['ResizableIntegerArray']` key constant, keyed `set` on
`ResizableIntegerArray`/`ResizablePMCArray`) has not checked any of it. Running the EXPECT corpus
and `tests/parrotvm/` under a real `parrot` would close this.

## `--target=m32c`/`--target=r32c` array elements wider than one word read/write only their first word

Affects `src/codegen/m32c/M32cCodegen.cpp`'s/`src/codegen/r32c/R32cCodegen.cpp`'s
`genIndex()`/`genIndexAddr()`: an array element's effective address is
correctly scaled by its real element width, but the actual load/store
through that address always reads/writes exactly one word (`ld`/`st`) or
one byte (`ldb`/`stb`), regardless of the element type's width. A
`long`/`long long` *array* element (not a plain scalar - those go through
the unaffected `Var`/`Assign` word-count-generic path) silently reads/
writes only its low word; the other words are never touched.

Not yet fixed - would need `genIndex()`/`genIndexAddr()` to loop over
`wordCountOf(elementType)` words the way the scalar `Var`/`Assign`/
dereference paths already do.

## `--target=m32c`/`--target=r32c` can't multiply or divide two `long long` values

Affects `src/codegen/m32c/M32cCodegen.cpp`'s/`src/codegen/r32c/R32cCodegen.cpp`'s
`genWideMul()`/`genWideDivMod()`: `long`/`unsigned long` (32 bits) multiply/divide/modulo
use the real `MULL`/`DIVUL`/`DIVXL` 32-bit-pair-register instructions, but
`long long` (64 bits) has no corresponding hardware, so it's a hard
compile error - the same gap `src/codegen/m16c/M16cCodegen.cpp` already has
for every `long`/`long long` multiply/divide (M16C has no 32-bit hardware
multiply/divide at all). `tests/run_tests.sh`'s `is_known_unsupported()`
excludes `types_longlong_divmod.c`/`types_longlong_divmod_repeated.c` for
`m32c`/`r32c` accordingly.

Not yet fixed - would need a hand-written 64-bit multiply/divide routine
(built from 32-bit pieces) verified against a real M32C/R32C simulator,
which isn't available (see this file's own M32C/R32C-simulator entries
above).

## `--target=z80-coleco` programs that multiply/divide/modulo/shift-by-variable, or deref through a pointer that spills, write through compiler-internal scratch cells placed in the same ROM-mapped cartridge image as code

Affects `src/codegen/z80/Z80Codegen.cpp`'s `declareTemp()`-based scratch
cells (`ac`/`_bc`/`cx`/`dx`/`ptr`, plus `wideScratch()`'s `a*`/`b*`/
`r*`/`ret*`/`wacc` - see `genWideMul()`/`genWideDivMod()`/`genWideShift()`/
`genWideAdd()`, all of which read/write these), and
`src/linker/factory/ColecoLinkerFactory.cpp`'s/`Z80LinkerFactory.cpp`'s
shared "lay everything out in one address space starting at
`baseAddress`" model (`GenericLinker.cpp`'s `merge()`, no Harvard
code/data split wired up for this backend - contrast
`GenericLinkerConfig::dataBaseAddress`, which `pic16`/`pic18`/`avr` do
use).

Every Z80 C object - `Z80Assembler.cpp`'s `declareTemp()` emits each
scratch cell as an ordinary `lbl: db 0, 0` inside that same object's own
assembled bytes, not a separately-addressed data segment - gets linked
into the cartridge image at `$8000` and up, same as its own code. On a
real TRS-80 (`z80` target) that's fine: `$8000` is ordinary, writable
RAM there. On a real ColecoVision, `$8000`-`$FFFF` is the cartridge's
own read-only ROM - a write through one of these scratch cells (any
16-bit multiply/divide/modulo/shift-by-a-variable-amount, or a spilled
pointer dereference - see the `Z80Codegen.cpp` function references above)
is a no-op on real hardware instead of actually updating the value,
silently producing a wrong result rather than a crash. `tests/
run_coleco_rt_tests.sh`'s own z80-python-based harness can't catch this
either: its synthetic memory array has no concept of read-only regions,
so a scratch-cell write there "succeeds" even though the same write
would do nothing on real hardware.

Not yet fixed - would need either a real Harvard code(ROM)/data(RAM)
split for this backend (wiring `dataBaseAddress` through
`Z80Codegen.cpp`'s own global/temp placement the way `pic16`/`pic18`/
`avr` already do for their own Flash/RAM split) or some other way to
keep these specific scratch cells out of the cartridge image.
`src/rt/coleco/coleco.c`'s own functions
avoid every operation that would trigger this (no multiply/divide/
modulo/variable-shift, and no pointer spills past a single array
index), so they're themselves unaffected - this only bites a *caller's*
own C code once it does any of those things.

## `--target=z80` programs that write to real memory within roughly 1-2KB of `$FFFF` (while any function is still on the call stack) can silently corrupt their own return addresses/locals and hang

Affects `src/codegen/z80/Z80Codegen.cpp`'s `kStackTop` (hardcoded at
`$FF00` for every z80 platform - `--target=z80`/`z80-coleco` alike;
confirmed no `Variant`-style mechanism exists to relocate it the way
`M6502Codegen.h`'s `frameStackBase()` does for `atari2600`).

The Z80's hardware stack (`CALL`/`RET`/`PUSH`/`POP`, and every Local's/
Param's own `IX`-relative frame slot - see `Z80Codegen.h`'s own header
comment) starts at `$FF00` and grows downward from there, with no fixed
lower bound: at the moment any given instruction runs, the real
in-use stack region is `[SP, $FF00)`, and how far below `$FF00` that
reaches depends entirely on the current call depth and how many
Locals/Params are in scope - there's no compile-time constant a program
could check against. A program that writes to an address close enough
to `$FF00` (confirmed empirically: as little as ~15-250 bytes below it,
scaling with call depth) overwrites its own return address and/or
local variables instead of whatever it meant to write, with no crash or
diagnostic - just silently wrong behavior, typically an infinite loop
once the corrupted return address or loop-counter local takes effect.
`src/rt/trs80/`'s video RAM (`$3C00`-`$3FFF`) and `src/rt/coleco/`'s VDP
(behind ports, not direct memory addresses) sit nowhere near this, so
neither is affected; `src/rt/cpc/`'s screen RAM genuinely does reach
`$FFFF` on real hardware, so `cpc_cls()`/`cpc_set_pixel()` deliberately
leave the last 512 bytes (`$FE00`-`$FFFF`) of that 16KB window
untouched - a comfortable, but still empirical rather than proven,
margin above the observed danger zone - see `src/rt/cpc/cpc.h`'s own
header comment.

Not yet fixed - would need `kStackTop` to become relocatable (the same
kind of `Variant` mechanism `M6502Codegen.h` already has for
`atari2600`'s own zero-page/frame-storage relocation) so a future z80
platform whose own hardware also reaches high memory could move the
stack somewhere genuinely clear of it, or some other way to reserve a
provably-safe margin instead of an empirically-chosen one.

## PDP-7/PDP-1 codegen still pay the full sign-dispatch cost inline for a variable comparison operand outside the idioms the optimizer can prove non-negative

Affects `src/codegen/pdp7/Pdp7Codegen.cpp`'s `emitSignedLtCells()`/
`genCompareCells()` and `src/codegen/pdp1/Pdp1Codegen.cpp`'s `emitLt()`.

`src/optimizers/induction_nonneg/InductionNonNegative.cpp` proves
non-negativity for two narrow, common idioms - a Local slot initialized to
a non-negative literal and only ever incremented by a positive literal
inside the one loop that owns it (the `for(i=0; i<N; i=i+1)` desugaring),
or decremented by a positive literal step whose owning loop's guard
(`i>C`/`i>=C`) already proves `i` stays high enough to absorb that step
without crossing zero (the `for(i=N; i>0; i=i-1)` desugaring) - with no
other write or `&slot` anywhere in the function.
`src/optimizers/guard_nonneg/GuardNonNegative.cpp` separately covers the
one other idiom either backend recognizes: a value proven non-negative
across a dominating `if (slot >= 0) { ...uses of slot... }` guard (or
`> 0`/`0 <= slot`/`0 < slot`). Both passes mark the same slot-level
`knownNonNegative` flag (`ir/IR.h`), which each backend's own comparison
lowering treats the same as a literal operand with a known sign -
`genCompareCells()`'s `ready()`/`hasStaticSign()` for pdp7, `emitLt()`'s
own `hasStaticSign()` for pdp1. Both also recognize a boolean-valued
*other* operand (a comparison/logical operator, or `!`, which always
evaluates to 0 or 1) as good enough to justify applying an already-known
non-negative sign to its sibling.

Still open: any value range narrower than "always non-negative from zero"
that isn't one of the two loop shapes, the one guard shape, or a
boolean-valued expression above still pays the full dynamic sign dispatch
(pdp7's shared `__cmp_lt` subroutine, or pdp1's inline `sma` dispatch).
Closing that remaining general case would need a real value-range-
analysis pass, which still doesn't exist anywhere in this codebase (no
`ValueRange`/range-tracking code in `src/ir` or `src/codegen`, and no
control-flow-sensitive fact tracking either - only the slot-level
`knownNonNegative` flag the two idioms above set) - a substantial
undertaking on its own, not attempted here. Still specific to these two
targets: pdp7 and pdp1 both have no condition-code/flags register, so
every signed `<` needs sign-based dispatch machinery at all, unlike
i386/6502 (one native compare instruction, correct for either operand's
sign, for free) or pdp10/pdp11 (native signed-comparison/branch
instructions with no per-operand sign dispatch of their own to skip, and,
for pdp11, real condition codes besides) - there's nothing for this
optimization to port to on either of those two.

## A packed struct can still land at a misaligned absolute address on `mips`/`r10000`

Affects `src/codegen/mips/MipsCodegen.cpp`'s frame-offset/global-placement
handling of a `@packed`-struct-typed slot (see `docs/language.md`'s own
"Structs" section for what `@packed` means).

`IRBuilder.cpp`'s `checkPackedAlignmentSafety()` only rejects a packed
layout where one member's byte offset *relative to the struct's own
start* isn't a multiple of that member's own alignment - it says nothing
about whether the struct's start itself, once placed in a stack frame or
as a global, ends up at an address whose own alignment the backend's
plain `lw`/`sw` can actually use. A packed struct's own `structAlign` is
1 (no padding), so nothing currently pads its frame offset up before
subtracting its exact byte size from `fp`: confirmed via the emitted
asm for `tests/struct_packed_basic.c`'s `struct Mixed @packed { int b;
char a; char c; }` (size 6) - its one local lands at `addiu t2,fp,-6`,
2 bytes short of a 4-byte boundary, and the `int b` member's `stind`
(a `sw`) at that address is a genuine MIPS misaligned-word trap, not
just a wrong value. The same compounds for `tests/struct_packed_array.c`:
even a base address padded to 4 bytes would still put element 1 at
`base+6`, itself 2 bytes off, since nothing pads the packed *size*
either - fixing this for real means either forcing a packed struct's
size up to its natural alignment when it's used as an array element
(which would take back some of what `@packed` is for), or giving MIPS
real unaligned-access codegen for a struct member load/store the way
`pdp7`/`pdp10`/`pdp11` already compose multi-byte access from smaller
pieces rather than trusting a single hardware instruction.

Confirmed via `tests/struct_packed_basic.c` and `tests/struct_packed_array.c`
failing on `r10000`/`mips` with a qemu monitor crash (not a wrong
value - a real trap), while every other simulator-verified backend
(`i386`, `vax780`, `pdp7`, `pdp10`, `pdp11`, `armv7a`, `armv8a`/`arm64`,
`armv7a-m`/`cortex-m3`, `powerpc`, `alpha`, `saturn`)
tolerates the same misalignment, either in hardware or via this
codegen's own byte-composed load/store. Not yet fixed; both tests are
skip-listed for `r10000` in `tests/run_tests.sh`'s `is_known_unsupported()`
rather than left as an unexplained failure.

## `--target=6809` and its CoCo runtime have no automated execution test

Affects the whole `6809` backend (`src/codegen/m6809/M6809Codegen.cpp`,
`M6809Assembler.cpp`) and `src/rt/coco/`: no verified pure-Python 6809
CPU core has been found on PyPI (unlike `z80-python`/`py65` for the
Z80/6502 families - see `tests/run_tests.sh`'s own `z80`/`6502` tool-
check arms), so `tests/run_tests.sh --target=6809` deliberately fails
loudly with a clear message instead of silently skipping or faking a
pass - see its `6809)` tool-check arm. `check_6809()` in that script is
scaffolded (same shape as `check_z80()`, reading the result out of `D`
instead of `HL` since the 6809 is big-endian) but not wired into the
dispatch `case` below it, since it can't actually run yet.

Everything else about this target has been verified as far as possible
without execution: `make build`'s own build is clean, `tests/
m6809_assembler_test.cpp` asserts exact opcode bytes against the real
MC6809 instruction encoding, `tests/m6809_link_test.py` covers object-
mode linking, and the generated assembly for the shared `tests/*.c`
battery has been read by hand and looks correct - but none of this is
the same as running real 6809 machine code. Remove this entry once a
suitable Python 6809 emulator package is found and `check_6809()` is
wired into the dispatch.

## `--target=6809-vectrex` programs that multiply/divide/modulo/shift-by-variable, or deref through a pointer that spills, write through compiler-internal scratch cells placed in the same ROM-mapped cartridge image as code

Affects `src/codegen/m6809/M6809Codegen.cpp`'s `declareTemp()`-based
scratch cells (`ac`/`_bc`/`cx`/`dx`/`ptr`, the same ones `VectrexLinkerFactory.cpp`'s
entry object declares right after its own `halt:` loop) and
`GenericLinker.cpp`'s shared "lay everything out in one address space
starting at `baseAddress`" model - the exact same root cause as this
file's own `z80-coleco` entry above, just on the 6809 side.

`6809-vectrex`'s `baseAddress` is `$0000`, the address the Vectrex maps
its cartridge ROM at, so every scratch cell - and every global the linker
places after it - ends up inside that same read-only cartridge image. A
real Vectrex can't write through any of them: any 16-bit multiply/divide/
modulo/shift-by-a-variable-amount, or a spilled pointer dereference (the
operations that use these scratch cells - see `M6809Codegen.cpp`'s own
`genWideMul()`/`genWideDivMod()`/`genWideLoad()`/`genWideStore()`), is a
no-op on real hardware instead of updating the value, silently producing
a wrong result rather than a crash. The plain `6809` target doesn't have
this problem - its `baseAddress` ($3000) is ordinary CoCo RAM.

Not yet fixed - same fix shape as the `z80-coleco` entry: a real Harvard
code(ROM)/data(RAM) split for this backend (wiring
`GenericLinkerConfig::dataBaseAddress` through `M6809Codegen.cpp`'s own
global/temp placement, pointed at the Vectrex's $C800-$CFFF RAM window,
the way `pic16`/`pic18`/`avr` already do for their own Flash/RAM split).
`src/rt/vectrex/vectrex.c`'s own functions don't hit this themselves (no
multiply/divide/variable-shift/spilled-pointer code in them), but any
game logic that does will.

## `--target=6809-vectrex` and its runtime have no automated execution test

Affects the whole `6809-vectrex` target (shares `src/codegen/m6809/
M6809Codegen.cpp`/`M6809Assembler.cpp` with plain `6809` - see that
target's own "no automated execution test" entry above for why no
verified Python 6809 CPU core exists) and `src/rt/vectrex/`: there is no
verified Vectrex emulator wired into this project either (unlike, say,
`py65` for 6502 targets), so `tests/run_tests.sh --target=6809-vectrex`
is compile-only and `examples/6809-vectrex`'s own `make test` only
confirms the cartridge image was produced, not that it does anything
real hardware or an emulator would agree with.

Verified as far as possible without execution: `make build`'s own build
is clean; `tests/vectrex_format_test.cpp` checks the cartridge header/
padding/signature logic byte-for-byte against the documented header
layout; the BIOS call addresses `src/rt/vectrex/vectrex.h` wraps were
cross-checked against two independent community sources where noted
there - but none of this is the same as running real 6809 machine code
against a real (or emulated) Vectrex BIOS. Remove this entry once a
verified Vectrex emulator is found and wired into `run_tests.sh`.

## `--target=6809-vectrex`'s runtime has no text printing, sound, or line drawing

Affects `src/rt/vectrex/vectrex.h`/`vectrex.c`: the BIOS's vector-font
text-printing routines (`Print_Str_*`) need a character-encoding table
this project has no independently verified source for; the AY-3-8912
sound-chip init/play routines need register-level PSG documentation this
project doesn't have verified either; and the low-level timed vector-list
line-drawing routines (`Mov_Draw_VLc_b`/`Mov_Draw_VLcs`) have addresses
confirmed by two sources but a calling convention (the vector-list's own
byte layout) that isn't. Only the single-dot-plot (`Dot_d`), beam-move
(`Moveto_d`), intensity, recalibration/recenter, and random-number BIOS
calls are exposed, plus a best-effort button-read whose exact bit layout
also isn't independently confirmed.

Not a bug in what's implemented - a deliberate scope cut, logged here per
this project's own documentation policy rather than silently omitted.
Fixing it means finding/verifying the missing BIOS calling conventions
(a real GCE technical reference, or a disassembly of the real BIOS ROM,
would resolve all three at once) and extending `vectrex.h`/`vectrex.c`
accordingly.

## `--target=tms9900` has no automated execution test

Affects the whole `tms9900` backend (`src/codegen/tms9900/
TMS9900Codegen.cpp`, `TMS9900Assembler.cpp`). No pip-installable Python
TMS9900 CPU core exists (searched directly - nothing on PyPI, unlike
`z80-python`/`py65` for the Z80/6502 families), so `tests/run_tests.sh
--target=tms9900` deliberately fails loudly with a clear message
instead of silently skipping or faking a pass - see its `tms9900)`
tool-check arm. There's no `check_tms9900()` scaffolded at all (unlike
`check_6809()` above), since no real core exists yet to eventually wire
one in against.

Verified as far as possible without a real, independent, checked-in
emulator: `make build`'s own build is clean with no warnings;
`tests/tms9900_assembler_test.cpp` asserts exact opcode bytes for every
one of the TMS9900's 69 real instructions against its own documented
opcode table (cross-checked against MAME's own `tms9900.cpp` decode
table); and, going a step further than `6809`'s "read by hand" level, a
small from-scratch TMS9900 interpreter (not checked into this project -
built purely as a development aid, covering only the instruction forms
this backend's codegen actually emits) was used to run real test
programs exercising int arithmetic/comparisons (signed and unsigned),
multiply/divide (the real hardware `MPY`/`DIV`), shifts, bitwise
operators (including the `SZC`+`INV` synthesis this architecture's
missing plain-AND instruction needs), pointers, arrays, recursion, and
ternary/logical operators - all producing correct results. Two real
bugs were found and fixed this way (a signed `<=`/`>=` swapped-operand
mix-up in `TMS9900Codegen.cpp`'s own `genCompare()`), along with two
bugs in that disposable interpreter itself (not in this project's own
code). `long`/`long long` isn't implemented at all (a deliberate scope
cut, not a bug - see `TMS9900Codegen.h`'s own header comment); every
code path that would need it throws a clear error instead of emitting
wrong code. Remove this entry once a suitable Python TMS9900 emulator
package is found (or written) and a real `check_tms9900()` is wired
into the dispatch.

## `--target=z8000` has no automated execution test

Affects the whole `z8000` backend (`src/codegen/z8000/Z8000Codegen.cpp`,
`Z8000Assembler.cpp`). No pip-installable Python Z8000 CPU core exists
(searched directly - nothing on PyPI). GDB's own built-in simulator
*can* run Z8000 code (`target sim`, selecting between the unsegmented
Z8002 and segmented Z8001 from the object code itself), but only when
GDB is built from source with that target configured in - not a
package `tests/run_tests.sh` can simply install the way it does
`z80-python`/`py65` for the Z80/6502 families - so this script
deliberately fails loudly with a clear message instead of silently
skipping or faking a pass - see its `z8000)` tool-check arm. There's no
`check_z8000()` scaffolded at all (unlike `check_6809()` above), since
no real core exists yet to eventually wire one in against.

Verified as far as possible without a real, independent, checked-in
emulator: `make build`'s own build is clean with no warnings;
`tests/z8000_assembler_test.cpp` asserts exact opcode bytes for every
instruction this backend's dialect uses, cross-checked against MAME's
own `z8000tbl.hxx`/`8000dasm.cpp` decode tables; and, the same way
`tms9900`'s own entry above describes, a small from-scratch Z8000
interpreter (not checked into this project - built purely as a
development aid, covering only the instruction forms this backend's
codegen actually emits) was used to run real test programs exercising
int arithmetic/comparisons (signed and unsigned), multiply/divide (the
real hardware `MULT`/`DIV` register-pair convention), variable-count
shifts (`rlc`/`rrc`-through-carry), bitwise operators, `char`
signed/unsigned loads and stores (`ldb`/`extsb`), pointers, arrays,
structs (including pointer-to-struct member access), global/local
`long` arithmetic, function pointers and computed calls, and
recursion with a deep local-variable frame - all producing correct
results (`ctests/test1`/`test2`/`test3` and `tests/z8000/*.c`). Several
real register-allocation/operand-order bugs were found and fixed this
way during development (the Z8000's own `op dst,src` convention,
backwards from the PDP-11 dialect's `op src,dst` this backend's design
was initially copied from; and `MULT`/`DIV`'s source operand needing a
register outside the destination pair, unlike this backend's first
draft). `long`/`long long` multiply/divide isn't implemented at all (a
deliberate scope cut, not a bug - see `Z8000Codegen.cpp`'s own
`genWideMul()`/`genWideDivMod()` comment, matching the PDP-11 backend's
own identical cut for the same reason); every code path that would need
it throws a clear error instead of emitting wrong code. Remove this
entry once a suitable Python Z8000 emulator package is found (or
written) and a real `check_z8000()` is wired into the dispatch.

## `--target=cp1610` has no automated execution test

Affects the whole `cp1610` backend (`src/codegen/cp1610/CP1610Codegen.cpp`,
`CP1610Assembler.cpp`). No pip-installable Python CP1610 (the
Intellivision's CPU) core exists. jzIntv, the real open-source
Intellivision emulator, needs copyrighted EXEC/GROM ROM images to boot
a real console - not something this project can legally bundle or
install - so `tests/run_tests.sh --target=cp1610` deliberately fails
loudly with a clear message instead of silently skipping or faking a
pass - see its `cp1610)` tool-check arm. There's no `check_cp1610()`
scaffolded at all, since no real core exists yet to eventually wire
one in against. There's also no example/runtime library for this
target (unlike most other platforms here) for the same reason: no
accessible, simulator-runnable Intellivision machine exists to target
one at.

Verified as far as possible without a real, independent, checked-in
emulator: `make build`'s own build is clean with no warnings;
`tests/cp1610_assembler_test.cpp` asserts exact opcode bytes for every
instruction this backend's dialect uses, cross-checked against MAME's
own `cp1610.cpp`/`1610dasm.cpp` decode tables; and, the same way the
`tms9900`/`z8000` entries elsewhere in this file describe, a small
from-scratch CP1610 interpreter (not checked into this project - built
purely as a development aid, covering only the instruction forms this
backend's codegen actually emits) was used to run real test programs
exercising int arithmetic/comparisons (signed and unsigned), the
software multiply/divide loops, variable-count shifts, bitwise
operators (including the De Morgan `|` synthesis this architecture's
missing `OR` instruction needs), `char` signed/unsigned loads and
stores, pointers, arrays (including a `long` array's own double-width
element stride), structs (including pointer-to-struct member access),
global/local `long` arithmetic, function pointers and computed calls
(built from a direct `r7` write, since this CPU has no register-
indirect call instruction), and recursion with a deep local-variable
frame - all producing correct results (`ctests/test1`/`test2`/`test3`
and `tests/cp1610/*.c`). Several real bugs were found and fixed this
way during development: `r5` turned out to be real hardware auto-
increment addressing (any `[r5]` access already advances `r5` by one
on its own), so this backend's first draft was double-advancing it
with an extra explicit `add 1,r5` between words of a wide load/store;
`widthOfType(t) == 1` can't tell a real `char` apart from a plain
`int` on this word-addressed target the way it does on a byte-
addressed backend (every scalar type up to `int` is 1 native word
here), so the first draft was silently re-truncating every `int`
(and pointer!) to 8 bits; `CMPR`/`SUBR`'s own real carry convention
turned out to be "carry = 1 means no borrow" (the opposite sense this
backend's unsigned comparison branches were first written assuming);
and a computed call's own return address needs to ride in `r5` (`JSR`'s
own real convention, which every prologue's `PSHR r5` already expects),
not be pushed by hand directly. `long`/`long long` multiply/divide
isn't implemented at all (a deliberate scope cut - see
`CP1610Codegen.cpp`'s own `genWideMul()`/`genWideDivMod()` comment,
even more justified here than on the Z8000/PDP-11 backends given this
CPU has no multiply/divide instruction even for a native-width value).
Remove this entry once a suitable Python CP1610 emulator package is
found (or written) and a real `check_cp1610()` is wired into the
dispatch.

## `make test`'s Apple II/TRS-80/ColecoVision runtime test scripts break when `$(TARGET)` is a relative path

Affects `tests/run_apple2_format_tests.sh`, `tests/run_apple2_rom_wrapper_tests.sh`,
`tests/run_trs80_rt_tests.sh`, and `tests/run_coleco_rt_tests.sh` - all
four share the same `RCC="$ROOT_DIR/build/bin/rcc"; for arg in "$@"; do
... RCC="$arg" ...; done` pattern, which takes a `path/to/rcc` argument
and stores it verbatim with no absolute-path resolution, then later does
`cd "$tmpdir"` before ever invoking `"$RCC"`. The root `Makefile`'s own
`test` target calls every one of these four with exactly `$(TARGET)` =
`build/bin/rcc` (relative, see `BIN_DIR`/`TARGET` near its top) - so once
the script's own `cd` lands it in a fresh `mktemp -d` directory, that
relative path no longer resolves to anything, and the script dies with
a plain `build/bin/rcc: No such file or directory` (bash's own
"couldn't exec" message, not one of the script's own) before running
any real check.

Confirmed directly: `./tests/run_apple2_format_tests.sh build/bin/rcc`
and `./tests/run_apple2_rom_wrapper_tests.sh build/bin/rcc`, run from the
repo root exactly the way `make test` runs them, both fail this way
(exit 127); `run_trs80_rt_tests.sh`/`run_coleco_rt_tests.sh` take the
same argument the same way and `cd` the same way, but exit earlier on
their own `z80-python not found` check in this environment, so this
wasn't directly confirmed for those two, just inferred from the
identical code shape. This is presumably why it's gone unnoticed: per
the "doesn't run `make test`/`run_tests.sh` in CI" entry above, nothing
in CI ever calls these scripts with a relative path (or at all) to
catch it. Not yet fixed - each script's `for arg in "$@"` loop needs to
resolve `$arg` to an absolute path (e.g. `RCC="$(cd "$(dirname "$arg")"
&& pwd)/$(basename "$arg")"`) before the later `cd "$tmpdir"`, the same
way `ROOT_DIR`/`SCRIPT_DIR` already resolve themselves a few lines
above.

## `tests/multidecl_array.c`/`tests/multidecl_scalar.c` fail on `--target=i386`/`i486`/`i586`/`cortex-m3`

Affects `src/codegen/i386/I386Codegen.cpp` (and `src/codegen/i486/I486Codegen.cpp`/
`src/codegen/i586/I586Codegen.cpp`, which both inherit `I386Codegen::generate()` unchanged, so
they reproduce the identical failure) and `src/codegen/armm/ArmMCodegen.cpp` (`cortex-m3`).
`multidecl_array.c` returns 1048915 rather than 339 on `cortex-m3`, and `multidecl_scalar.c`
returns large unrelated values (28497/1048611 rather than 35). Both tests read an uninitialized
automatic variable (`mid` in `multidecl_array.c`, `a` in `multidecl_scalar.c`), whose value C
leaves indeterminate, and their `EXPECT` values assume it reads as 0; a backend passes them only
when that stack slot happens to hold zero (`stm32` does, because its reset handler clears SRAM
and `main`'s frame is the first use of that memory). Either the tests should stop reading
uninitialized locals, or these backends' frames hold leftover values there. Excluded via
`is_known_unsupported()` for these targets in the meantime.

## A hexadecimal or octal integer constant that doesn't fit `int` is typed `long`/`long long`, never `unsigned int`

Affects `src/ir/IRBuilder.cpp`'s `literalType()`, on every target. C (6.4.4.1) gives an
unsuffixed hexadecimal or octal constant the first of `int`, `unsigned int`, `long`,
`unsigned long`, `long long`, `unsigned long long` that can represent it, but `literalType()`
walks only the decimal list (`int`, `long`, `long long`). On a target with 32-bit `int` and
`long`, `0xf0f0ff3c` therefore becomes a signed `long long` instead of `unsigned int`, so
`int x = -252641476; x != 0xf0f0ff3c` compares a sign-extended 64-bit `x` against 4042325820 and
is true, where C makes it false. On a 16-bit-`int` target, `0xFFFF` becomes `long` instead of
`unsigned int` the same way. Writing the constant with a `u` suffix gives the right type. Not
fixed: the AST `IntLit` doesn't record whether the literal was written in hex or octal, and
changing the type of such constants changes the arithmetic of existing programs on every target.

## cortex-m3: a `dw` holding an address isn't relocated under separate compilation

Affects `src/codegen/armm/ArmMAssembler.cpp` and `src/linker/factory/ArmMLinkerFactory.cpp`.
`ArmMCodegen.cpp` stores a global array initialized with addresses (for example a table of
function pointers, `tests/func_ptr_table_literal.c`) as `g_table: dw fn_f+1, fn_g+1`. In object
mode the assembler emits those words with their object-relative values and no relocation
(`ArmMDialect::relocateWords` is off for this target), so after `--link` the table holds `0x1`/`0x11`
instead of the functions' linked addresses, and calling through it jumps to the wrong place.
A whole-program `--format=raw` build is unaffected. Fixing it needs an absolute-32-bit
relocation kind for `cortex-m3` (turn on `relocateWords` with a `relocAbs32` kind in its dialect and register
`RelocKinds::patchAbs32` in `ArmMLinkerFactory.cpp`), as `stm32` already does.

## `src/rt/bbc/`'s runtime has no OSARGS, no OSGBPB disc-title/directory functions, and no OSBYTE/OSWORD call whose own result returns in X or Y

Affects `src/rt/bbc/bbc.h`/`bbc.c` (the BBC Micro MOS runtime library for
`--target=6502`). This dialect's own 6502 assembler
(`src/codegen/m6502/M6502Assembler.cpp`) has no `TAX`/`TXA`/`TAY`/`TYA`/
`STX`/`STY` of any kind (only `ldxi`/`ldyi`/`ldxi_hi`/`ldyi_hi`,
compile-time-constant-or-label-only immediate loads, and the
absolute-addressing `ldx`/`ldy` added for this library's own dynamic
file-handle argument - see that file's own `encodeInstr()` comment), so
a value MOS returns in X and/or Y rather than A can never be read back
into C-visible state. OSARGS (`$FFDA`) and OSGBPB's own disc-title/
current-directory/current-library/directory-listing functions (A = 5-8)
all return their own real result that way; every OSBYTE "read a system
variable" call (OSHWM, HIMEM, the VDU variables, INKEY's own time-limited
read) does too. None of these are implemented - only the documented
OSBYTE calls whose effect is the call itself (Escape enable/acknowledge,
keyboard auto-repeat, buffer flushing, vertical sync) are, via
`bbc_osbyte()`'s own generic A/X/Y-in escape hatch.

Not a bug in what's implemented - a deliberate scope cut, logged here
per this project's own documentation policy rather than silently
omitted. Fixing it for real needs either a genuinely wider assembler
extension (real `TAX`/`TAY`/`STX`/`STY` support, well past the narrow,
purpose-built mnemonics every 6502 runtime library here has added so
far) or some other way to get an X/Y-held result into a byte this
dialect's `sta` can actually read.

## `src/generated/CParser.cpp`'s `condExprSempred()` triggers `-Wunused-parameter`

Affects `src/generated/CParser.cpp`'s `condExprSempred(CondExprContext
*_localctx, size_t predicateIndex)` - ANTLR's C++ target emits this
helper (one of the generated semantic-predicate dispatchers for
`condExpr`'s operator-precedence alternatives) with a `_localctx`
parameter the generated body never reads, so `-Wall -Wextra` flags it.
Pre-existing in the checked-in `src/generated/CParser.cpp` (reproduces
identically from the parser grammar as it stood before the `const`
qualifier was added - confirmed by compiling that earlier commit's own
checked-in copy standalone), not something any grammar change
introduced; it simply went unnoticed because nothing had forced
`CParser.cpp` to recompile in a while, and `make`'s incremental
object-file caching meant the warning wasn't actually re-surfacing
each build. Not fixed here: `src/generated/` is machine output from
`scripts/generate-grammars.sh` (see the root `Makefile`'s own header
comment), never hand-edited, so the real fix has to be either an
upstream ANTLR C++-target template change or a build-level
`-Wno-unused-parameter` carve-out scoped to `src/generated/` alone -
out of scope for whatever grammar change happens to be the one that
next forces a rebuild of this file.

## Memotech MTX has no `rcc` support - its I/O port map/BIOS calls aren't verified against any reachable source

No `--target`/runtime library exists for the Memotech MTX (a documented request: "SEGA Master
System / Game Gear, Memotech MTX, Camputers Lynx" as platforms to add). The VDP (TMS9929A),
SN76489A, and keyboard-matrix port numbers, and whether the machine offers any ROM/monitor call
table the way MSX's BIOS does, were not found in any page this session could reach: the
Wikipedia article and the MEMU emulator's own `docs/index.html` both describe the hardware in
prose (chip names, RAM size) with no port/address tables, a cited "MTX Technical Specifications"
PDF (`mtxinfo.de/TechInfo.pdf`, only reachable via an archive.org mirror) and `primrosebank.net`
(the MEMU docs' own "definitive source of information about Memotech computers") were both
unreachable (TLS error), and the MEMU source itself wasn't fetched. Writing a runtime library
from guessed port numbers would risk silently wrong hardware behavior with nothing in this
project to catch it. Add support once a primary source (the TechInfo PDF, a MEMU source
checkout, or the MTX ROM disassembly) is actually readable.

## Camputers Lynx has no `rcc` support - its video/keyboard/sound hardware isn't verified against any reachable source

No `--target`/runtime library exists for the Camputers Lynx (not the Atari Lynx handheld - same
platform request as the Memotech MTX entry above). Wikipedia names the chips (a Motorola 6845
for video, a 6-bit DAC for sound) but gives no port numbers, video RAM base address, or keyboard
matrix layout; retroisle.com's own "Lynx Board Information"/"Lynx Firmware" sections, the most
likely source for a pinout or ROM disassembly, returned only empty section-index pages to this
session's fetches. MAME's own cassette-format loader (`camplynx_cas.cpp`) describes the tape
block structure in general terms but the source file itself returned HTTP 403 from the mirror
tried. Add support once a primary source (the MAME source via a reachable mirror, or a Lynx
technical manual/disassembly) is actually readable.

## The C grammar rejects an assignment target wrapped in redundant parens

Affects the C grammar/parser (`grammar/c/CParser.g4`/`src/generated/CParser.cpp`), discovered
while writing `src/rt/atari5200/atari5200.c`. An assignment whose left-hand side is a
dereference wrapped in one redundant, otherwise no-op pair of parens -
`(*(unsigned char *)addr) = value;` - fails with "syntax errors, not compiling";
`*(unsigned char *)addr = value;` (no outer parens) parses fine. Reproducible with a two-line
`.c` file against any target.

`expr`'s assignment alternatives (`assignDerefExpr`/`assignIndexExpr`/`assignExpr`/
`assignMemberExpr`/`assignMemberPtrExpr`) each pattern-match the LHS's literal surface syntax
(a leading `*`, a bare `IDENT`, `base.name`, `base->name`) directly in the grammar rather than
accepting any `condExpr` and checking assignability afterward; wrapping the LHS in parens routes
it through `condExpr`'s own generic `'(' expr ')'` alternative instead, which never reconnects
to an `assignOp`. Fixing this needs a generic `lhs=condExpr op=assignOp val=expr` alternative
with the "is this actually an assignable shape" check (unwrapping any redundant parens, then
requiring a deref/index/member/plain-ident) moved into `BuildAst.cpp`, replacing the current
shape-specific alternatives - not yet done; worked around in `atari5200.c`'s own
hardware-register macros by never emitting the parenthesized shape.

## `tests/struct_nonpow2_array_stride.c` fails on `avr`

Discovered 2026-11-20 while verifying the `emit()`-API conversion of `AVRCodegen.cpp` - confirmed
pre-existing and unrelated to that refactor (the generated assembly is byte-for-byte identical
before and after the conversion; `tests/run_tests.sh --target=avr` fails it the same way on the
unconverted original). `// EXPECT: 33`, gets 33 via `r16=58 r17=00` misread (wrong value entirely,
not just a wrong address read back consistently - see the test's own header comment on why it
checks the real pointer stride directly for exactly this reason). Likely the same family of
non-power-of-two (`sizeof(struct Three) == 3`) element-stride index-scaling issue other targets
have hit, but not yet confirmed to be the identical root cause - not root-caused for `avr`
specifically. Not in `tests/run_tests.sh`'s `is_known_unsupported()` skip-list yet.

## A C variable literally named `local` fails to compile on every target

Discovered 2026-11-27 while writing `tests/i286/pointers_structs.c`. Any program
with a variable, parameter, array or function named `local` (e.g. `int local = 5;` or
`int local() { return 3; }`, confirmed for a function on `8080` and `pic18`) fails
on every target with `internal error: rcc's own generated IR does not parse
against grammar/rccir/RccIRLexer.g4 + grammar/rccir/RccIRParser.g4 (... mismatched
input 'local' expecting IDENT)`, even without `--dump-ir` - rcc always round-trips
its own generated IR text through that grammar as an internal consistency check.
`local` is a reserved keyword in `grammar/rccir/RccIRParser.g4` (a `Local` slot's
own textual IR form), so `IRPrinter.cpp` prints an identifier named `local`
indistinguishably from that keyword, and the grammar then refuses to parse it
back as a plain `IDENT`. Not root-caused further or fixed (out of scope for the
i286 work that found it); `tests/i286/pointers_structs.c` avoids it by naming its
array `localArr` instead.

## `i286`'s protected-mode-only instructions have no CPU-execution test, only encoding tests

`lldt`/`sldt`/`ltr`/`str`/`lar`/`lsl`/`verr`/`verw`/`arpl` are checked byte-for-byte against the
80286 Programmer's Reference Manual (`tests/isa/x86_8086.txt`, `tests/i286_assembler_test.cpp`)
but never executed: they raise invalid-opcode in real mode, and nothing in rcc's test harness
switches the CPU into protected mode. The real-mode-usable part of the group (`smsw`/`lmsw`/
`clts`/`lgdt`/`sgdt`/`lidt`/`sidt`) and every general 80286 addition run under
`qemu-system-i386` (`tests/i8086/exec/i286_general.c`, `i286_system.c`), but qemu models a
386-class CPU, so 80286-specific behaviour - a real 80286 loads only 24 bits of `LGDT`/`LIDT`'s
base address, and its reset IDT limit and `SMSW` reserved bits differ - is not reproduced; no
emulator on `PATH` (`qemu-system-i386`, `dosbox-x`, `bochs`) models a true 80286.

## A `long`/`long long` assignment used as a value gives a wrong result on `pdp10`

Logged 2026-11-30 while auditing the `pdp11` backend. `Pdp10Codegen.cpp`'s wide `Assign` pops
the stored words off its stack and leaves nothing as the expression's value, so
`long a; long t; t = (a = 70000) + 1;` computes `t` from whatever the stack held instead of
70001 (`--target=pdp10` returns the wrong branch of `if (t != 70001)`). The same happens when
`--optimize`'s local CSE turns a repeated wide expression into an assignment to a temporary
inside a comparison. Other backends that keep wide values on a stack the same way haven't been
checked. `pdp11` leaves the assigned words on the stack as the value and discards a wide
expression statement's value in `ExprStmt` (`tests/pdp11/wide_assign_value*.c`).

## `z80-msx2`'s VRAM primitives can't reach the V9938's full 128KB range

Logged 2026-12-01 while adding `--target=z80-msx2`. The V9938/9958 VDP has up to 128KB of VRAM
(17 bits of address), but the Konamiman MSX2 Technical Handbook's own Appendix 1 (BIOS Listing -
cross-checked against the openMSX project's `mcp-openmsx` mirror of the same appendix) never
states how its MSX2-new VRAM entries (NSETRD/NSTWRT/NRDVRM/NWRVRM) would carry address bits past
what HL alone holds - only that, unlike MSX1's SETRD/SETWRT/RDVRM/WRTVRM/FILVRM, they aren't
limited to the TMS9918A's 14-bit range. `msx2_vram_read()`/`msx2_vram_write()` in
`src/rt/msx2/msx2.c` are accordingly documented and implemented as reaching only the full 16-bit
(64KB) range HL can address, not the complete 128KB - nothing in the only source checked says
what, if anything, selects the V9938's banked upper 64KB. Not fixed; would need a real MSX2 BIOS
disassembly or another primary source (e.g. the V9938 Technical Data Book's own R#14 page-select
documentation plus confirmation of how the BIOS itself exposes it, if at all) to verify.

## `ctests/test*/run_on_target.sh` runs the whole `tests/` suite instead of its own test

Logged 2026-11-30 while auditing the `pdp11` backend. The script sources `tests/run_tests.sh`
only up to a `^target_sources=()` line (an `awk` cut) to get the `check_<target>()` functions,
but `tests/run_tests.sh` has no such line, so the whole script is sourced: it runs every
`tests/*.c` and `tests/<target>/*.c` file for the target and exits before the
`case "$TARGET"` dispatch, so `ctests/test1/test1.c` (and test2/test3) never runs. Affects every
target.

## No verified Jupiter Ace emulator to run `z80-ace` examples/tests against

Logged 2026-12-01 while adding `z80-ace` (the Jupiter Ace). MAME's `ace` driver and the
standalone Ace emulators found while researching this platform (xAce, SpudACE, EightyOne) have
no confirmed scriptable/headless mode this project could drive from a test script the way
`z80-python` drives every other `z80` example - none advertise a documented command-line batch
mode or scripting API, unlike MAME's own `-listxml`/general automation support for drivers that
do. `tests/run_ace_rt_tests.sh` and `examples/z80-ace/test.py` instead run `src/rt/ace/`'s own
compiled output on `z80-python` (a real, independent Z80 core, not the Ace's own hardware),
checking the exact memory/port sequence `ace.h` documents rather than byte-identical Ace ROM/
hardware behavior - the same confidence limit `docs/platforms.md`'s own `zx81`/`z80-mtx` entries
already carry for the same reason. Not fixed; would need a verified scriptable Ace emulator to
close.
