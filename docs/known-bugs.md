# Known bugs

Defects that are understood but not yet fixed. Each entry gives the
affected code, the trigger, and the wrong behavior.

## A compound assignment converts its right-hand side to the left-hand side's type before the operation

`IRBuilder.cpp`'s `buildCompoundRhs()`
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

## `65c02`'s separate-compilation (`--format=coff` + `--link`) codegen has several pre-existing correctness gaps

Discovered wiring `--target=65c02` into `tests/run_link_tests.sh` for the first time (it was
previously untested there): `extern_dispatch`, `extern_prototype_args`, `signed_div`,
`static_linkage` and `unsigned_div` (existing two-file link test cases, already passing on
`6502` and several other targets) fail on `65c02` - wrong results or a simulator timeout, not a
compile/link error. Not root-caused in `M65C02Codegen.cpp`/`M65C02Assembler.cpp`; `65c02` isn't
wired into that harness's target dispatch until these are understood, so whole-program
(`--format=raw`) `65c02` compiles (the only mode `tests/run_tests.sh` exercises) are unaffected.

## `~` on a `long` complements only its high word on `pdp11`

On `--target=pdp11`, `long a = 5; long c =
~a;` leaves `c` as `-65531` (0xFFFF0005) instead of `-6`: the low word of the operand is not
complemented. Not root-caused in `Pdp11Codegen.cpp`.

## A packed struct can land at a misaligned address on `sparc`

The same layout gap as the `mips`/`r10000`
entry below: nothing pads a `@packed` struct's frame offset or array stride up to the alignment
of its widest member, and `SparcCodegen.cpp` accesses each member with one plain `ld`/`st`/
`lduh`/`sth`, so an `int` member at a non-multiple-of-4 address raises SPARC's
mem_address_not_aligned trap. `tests/struct_packed_basic.c` and `tests/struct_packed_array.c`
(element 1 of `struct Mixed @packed { int b; char a; char c; }` starts at byte 6) both stop with
that trap under `qemu-system-sparc`; both are skip-listed for `sparc` in `tests/run_tests.sh`'s
`is_known_unsupported()`.

## A packed struct can land at a misaligned address on `tms320c6713`

The same layout gap as the `sparc`
entry above: nothing pads a `@packed` struct's frame offset or array stride up to the alignment
of its widest member, and `Tms320C6713Codegen.cpp` accesses an `int` member with one `LDW`/`STW`,
whose address SPRU733A requires to be word-aligned. `tests/struct_packed_basic.c` and
`tests/struct_packed_array.c` put such a member at a non-multiple-of-4 address;
`tests/tms320c6713_sim.py` stops on the misaligned access instead of guessing what the hardware
returns. Both are skip-listed for `tms320c6713` in `tests/run_tests.sh`'s
`is_known_unsupported()`.

## `pic16` calls that overflow the 32-byte software stack silently corrupt globals

Every Local/Param frame lives on `SSTACK`,
a fixed 32-byte block (`kPIC16SStackSize` in `PIC16Assembler.h`) right below the globals, and
neither `emitPrologue()` nor `pushCell2()` in `PIC16Codegen.cpp` checks `SP` against its end. A
call chain well within the 8-level hardware stack can still outgrow it: `int g = 5; int f(int n)
{ int a = n; int b = n; int c = n; if (n == 0) return g; return f(n - 1) + a + b + c - 3 * n; }`
with `main` returning `f(5) * 100 + g` gives -13824 on gpsim instead of 505, because the deeper
frames overwrite `g` and each other. Calls nested more than 8 deep also overflow the hardware
return-address stack, which wraps silently on real PIC16 silicon (`tests/recursion.c` never
reaches its halt loop); that one is a hardware limit, but nothing reports it either.

## `pic18` calls that overflow the 48-byte frame stack silently corrupt globals

Every Local/Param frame lives on `FSTACK`,
a fixed 48-byte block (`kFrameStackBytes` in `PIC18Codegen.cpp`) right below the globals, and
neither `emitPrologue()` nor the call sequence in `PIC18Codegen.cpp` checks the new frame against
its end. `int g = 5; int f(int n) { int a = n; int b = n; int c = n; if (n == 0) return g; return
f(n - 1) + a + b + c - 3 * n; }` with `main` returning `f(5) * 100 + g` gives 0 on gpsim's
PIC18F2420 instead of 505 (each level takes 9 bytes, so the sixth overruns into `g`); `f(2)` gives
the right 505. A call chain deeper than the 31-level hardware return stack instead resets the chip
(the erased configuration sets `STVREN`) and restarts the program, which nothing reports either
(a 40-deep recursion of a function with no parameters or locals does this on gpsim; 25 deep runs).

## `pdp1` `unsigned int` values from 2^17 to 2^18-1 divide and convert as negative numbers

`Pdp1Codegen.cpp` keeps every value in the
machine's one's-complement form, so an `unsigned int` whose bit 17 is set is treated as a negative
magnitude by the divide routine: `u = 0377777; u = u + 1; u / 2u` doesn't give 0200000. Converting
a negative `int` to `unsigned` keeps its one's-complement bits instead of adding 2^18
(`(unsigned)-8` stores 0777767, not 0777770). Decimal literals of 2^17 and above are `long`,
which this backend rejects, so a program reaches this range only through arithmetic or
conversion. `tests/types_shift_signedness.c`, `tests/unsigned_compound_div.c`,
`tests/unsigned_div_edges.c` and `tests/unsigned_div_mod.c` are skipped on `pdp1` in
`tests/run_tests.sh` for this reason.

## `6502`'s assembler silently mis-relocates some hand-written asm under separate compilation

Affects `6502` only - `65c02`'s assembler has the same defects fixed. In object mode (`--format=coff`/`elf`/...), `src/codegen/m6502/M6502Assembler.cpp`
emits no relocation and no error for: a branch (`beq`/`bne`/...) to an external symbol (the
displacement is computed against 0); a label of the same object, or an external symbol, used as
a zero-page operand (`ldaind`/`staind`); a label difference such as `ldai L2-L1` (it gets a
`..` base-shift relocation, so the constant is shifted by the object's base); a second external
symbol in one expression (only the last one is relocated); and `ldai_hi`/`ldxi_hi`/`ldyi_hi` of
a label plus a non-page-multiple offset (the low byte's carry into the high byte is lost). It
also accepts a label defined twice, keeping the second address. Code M6502Codegen.cpp generates
never uses these forms; only an `asm { }` block can.

## Most in-process assemblers crash on an operand shape that belongs to another target

The shared grammar (`grammar/rccasm/RccAsm.g4`)
accepts TMS320C6713's `*reg` memory operands and the 8086's `a:b` pair/far-address operands for
every target, so an `asm { }` block containing one passes the C-level syntax check, but each
assembler's operand builder then reads the operand's plain expression, which is null for those
shapes, and rcc dies with SIGSEGV instead of reporting an error. `asm { nop *b }` or
`asm { nop a:b }` crashes `--target=` 2a03, 5200, 6502, 65c02, 6809, 6809-vectrex, 8008, 8080,
alpha, armv7a, armv8a, atari2600, avr, cortex-m3/m4/m7/cortex-m33, cp1610, cp1610-intv, i386, i486, i586,
m16c, m30626fjpfp, m32c, pdp10, powerpc, r4000, r10000, r32c, riscv32, riscv64, saturn, sparc,
stm32, tms9900 and z8000 (each `--format=raw`). `Z80Assembler.cpp`'s `buildOperand()` rejects
these shapes with an error naming the operand; the others need the same check.

## `--target=8080` divides signed values unsigned in `/=`/`%=`, and mis-evaluates some `long` shifts

Affects `8080` only - `z80`'s code generator has the same three defects fixed. In `src/codegen/i8080/I8080Codegen.cpp`:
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

Both files expect `syntax error at column 20:
missing ']' at ','`, but the shared asm parser reports `no viable alternative at input 'r1,'`
(`'x1,'` on arm64) for the same line and column, so `tests/run_arm_asm_tests.sh` and
`tests/run_arm64_asm_tests.sh` fail and `make test` stops there. The block is still rejected with
the right line number; only ANTLR's wording differs.

## `tests/optimize_local_array_init_chain.c` and `tests/optimize_local_array_init_global_ref.c` return 0 on `m16c`; `tests/run_parrotvm_tests.sh`'s `dump_asm` case can't compile

`tests/run_tests.sh
--target=m16c` reports `expected 7, got 0` and `expected 9, got 0` for those two files (both pass
on `z80`). `tests/run_parrotvm_tests.sh`'s `dump_asm` case fails with `--out=build/prog.pir is
the file --dump-asm writes; choose another output path`, the collision check
`tests/dump_output_collision_test.py` covers, so the script's own command line needs a different
`--out`. Neither is root-caused.

## `--target=8008 --link --format=raw` skips the 0x3C00 fixed-RAM image-size check that single-file `--format=raw` applies

A
single-file `--format=raw` build on the `8008` target now rejects an image that reaches the
0x3C00 boundary where the chip's fixed RAM cells (stack/frame bookkeping) start, but the same
check isn't applied when the image comes from `--link`'ing multiple object files: a multi-object
8008 program can link to an image past 0x3C00 and silently corrupt the fixed RAM area at load
time instead of getting a build-time error.

## `tests/run_link_tests.sh --target=avr`'s `static_linkage` case links a global's initializer wrong when the global is defined in a different object file than `main`

A global
variable declared with an initializer in an object file other than the one containing `main`
never actually receives that initial value in the linked image: `static_linkage` expects `112`
and gets `111`. `AVRCodegen.h`'s own header comment already documents the underlying limitation:
the per-object data-initialization code AVR codegen emits only runs for globals defined in the
same translation unit it also emits `main`'s startup code into.

## `tests/run_pcbios_tests.sh` fails every test under CI's Linux `dosbox-x`, but all pass locally under a current Homebrew `dosbox-x` on macOS

Under CI's Linux `dosbox-x` (Ubuntu `noble`'s only packaged build, `2024.03.01+dfsg-1build2`,
unpinned by `platformtests.yml`), every one of `tests/run_pcbios_tests.sh`'s 17 checks FAILs with
`(missing - program crashed or never reached the write)` (the script's own `read_byte()`
placeholder for "the test program's `.com` never wrote the file it was supposed to"), while
`examples/8086-pcxt`'s own `test.py`-based check - built from the exact same `pcbios.c`/`msdos.c`,
run immediately before it in the same job via the same `dosbox-x` invocation shape - passes. All
17 checks pass locally on macOS under Homebrew `dosbox-x` against the identical committed
sources, so this doesn't reproduce outside CI.

Not root-caused. The one concrete difference between the passing `test.py` program and every
failing `run_pcbios_tests.sh` program is that every `run_pcbios_tests.sh` test's own
`write_byte_helper_c` round-trips through `dos_create()`+`dos_buf_set()`+`dos_write()`+
`dos_close()`, while `test.py`'s `main.c` only calls `dos_create()` (no `dos_write()`) - so
`msdos.c`'s `dos_write()` (or something specific to the combination of a BIOS call from
`pcbios.c` immediately followed by an `INT 21h/40h` write) failing silently under CI's specific
`dosbox-x` build is the leading theory, not confirmed. Root-causing this needs either that exact
`dosbox-x` build reproduced locally (or its stderr captured instead of discarded, in
`tests/run_pcbios_tests.sh`'s own `run_com()`) to see what actually happens on that build, or
confirmation this is a `dosbox-x`-version-specific defect worth pinning around.

`./tests/run_pcbios_tests.sh build/bin/rcc` is commented out of `platformtests.yml`'s own Linux
"Run example tests needing a target simulator" step so CI stays green rather than reporting this
as a `pcbios.c`/`msdos.c` regression - re-add it once this is root-caused.

## `tests/compound_assign_inc_dec_ternary.c` fails on `i8008`

`// EXPECT: 1`; `tests/run_tests.sh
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

## `--target=z80-msx2` programs keep their globals and scratch cells in cartridge ROM

Affects `makeMsx2Linker()` in `src/linker/factory/MsxLinkerFactory.cpp` (cartridge linked at
`$4000`, inside the `$4000`-`$BFFF` ROM window). It uses the plain `Z80Codegen` variant, which
emits every global and every shared scratch cell (`ac`, `_bc`, `cx`, `dx`, `ptr`, the `w*` wide
cells - see `kZ80SharedCellsAsm`) as bytes in the linked image, so on real hardware every write to
one is lost: a function's return value (`ac`), any global, and every wide or
multiply/divide/shift-by-variable operation read back whatever the ROM holds.
`--target=z80-coleco`, `--target=z80-gamegear`, `--target=z80-sms` and `--target=z80-msx` avoid
this: their `Z80Codegen` variants reserve those cells with the assembler's `ram` directive and
`makeZ80CartridgeLinker()` (`Z80CartridgeLinker.h`) places them in the machine's RAM. MSX2 has the
MSX memory map, so its fix can use `Z80Codegen::Variant::Msx` and `makeMsxLinker()` as they are
(or a copy with MSX2's own entry sequence).

## `--target=z80-msx` programs larger than 16KB run code from an unselected page 2

`--format=msxrom` accepts images up to 32KB, linked contiguously from `$4000`, so anything past
`$7FFF` lands in page 2 (`$8000`-`$BFFF`). The BIOS selects only page 1 of the cartridge's slot
before calling INIT, and the entry sequence (`src/codegen/z80/Z80MsxEntry.h`) does not select the
cartridge's slot for page 2 (MSX2 Technical Handbook, Chapter 5 section 7, the 32KB cartridge
example using ENASLT), so on real hardware a call or read into that half reaches whatever page 2
held (RAM on most machines). `tests/msx_sim.py` maps both pages to the cartridge, so its tests
don't catch this. Programs up to 16KB are unaffected.

## `--target=z80` programs that write to real memory within roughly 1-2KB of `$FFFF` (while any function is still on the call stack) can silently corrupt their own return addresses/locals and hang

Affects `src/codegen/z80/Z80Codegen.cpp`'s `kStackTop` (hardcoded at
`$FF00` for `--target=z80` and every Z80 platform built on it except
`z80-coleco`, whose entry sequence sets SP to `$7400`, the top of its
1KB of RAM - see `src/codegen/z80/Z80ColecoEntry.h`).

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
`src/rt/trs80/`'s video RAM (`$3C00`-`$3FFF`) sits nowhere near this, so
it is not affected; `src/rt/cpc/`'s screen RAM genuinely does reach
`$FFFF` on real hardware, so `cpc_cls()` and the `cpc_set_pixel*()`
functions deliberately leave the last 512 bytes (`$FE00`-`$FFFF`) of that
16KB window untouched - a comfortable, but still empirical rather than
proven, margin above the observed danger zone - see `src/rt/cpc/cpc.h`'s
header comment.

Not yet fixed - would need `kStackTop` to become relocatable (the same
kind of `Variant` mechanism `M6502Codegen.h` already has for
`atari2600`'s own zero-page/frame-storage relocation) so a future z80
platform whose own hardware also reaches high memory could move the
stack somewhere genuinely clear of it, or some other way to reserve a
provably-safe margin instead of an empirically-chosen one.

## `--format=amsdos` doesn't reject a program too large to load under AMSDOS

A `--target=z80` program links at `$8000` and
AMSDOS loads it there, but on a disc CPC everything from `$A67C` up is AMSDOS's and the
firmware's own RAM (buffers, jumpblocks, the firmware stack, and the interrupt handler's
workspace). An image longer than about 9.8KB (`$267C` bytes) overwrites that RAM while it loads
or as soon as an interrupt arrives, and the machine crashes. `AmsdosFormatWriter` and the z80
linker write such an image without any warning. `tests/run_cpc_rt_tests.sh`'s
`globals_live_in_loaded_ram` case checks its own small image stays below `$A67C`, but nothing
checks a user's program.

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
(`i386`, `vax-KA780`, `pdp7`, `pdp10`, `pdp11`, `armv7a`, `armv8a`/`arm64`,
`armv7a-m`/`cortex-m3`, `powerpc`, `alpha`, `saturn`)
tolerates the same misalignment, either in hardware or via this
codegen's own byte-composed load/store. Not yet fixed; both tests are
skip-listed for `r10000` in `tests/run_tests.sh`'s `is_known_unsupported()`
rather than left as an unexplained failure.

## `--target=6809-vectrex` places globals and compiler scratch cells in the read-only cartridge image

Affects `src/codegen/m6809/M6809Codegen.cpp` and `src/linker/factory/VectrexLinkerFactory.cpp`
with `GenericLinker.cpp`'s single address space starting at `baseAddress` - the same root cause
as this file's `z80-msx2` entry, on the 6809 side.

`6809-vectrex` lays everything out from `$0000`, where the Vectrex maps its cartridge ROM. The
scratch cells (`ac`/`_bc`/`cx`/`dx`/`ptr` and the `long` cells `wa0`-`wa3`/`wb0`-`wb3`/
`wret0`-`wret3`/`wacc`) and every global therefore land in ROM, and real hardware cannot write
them. `genExpr()` leaves every expression's value in `ac`, so on a real Vectrex almost any
expression, assignment to a global, or `return` of a computed value reads back ROM contents
instead of the value just stored. `src/rt/vectrex/vectrex.c` is affected too: it passes BIOS
arguments through globals (`vectrex_arg_a` and the others). Only the stack, set to `$CBEA`, is in
RAM. `tests/vectrex_sim.py` lets the cartridge area be written (and counts the writes in
`cartridge_writes`) so the rest of the target can be tested.

Not yet fixed. The fix has the shape `--target=z80-coleco` uses (`Z80Codegen::Variant::Coleco`):
a code (ROM) / data (RAM) split for this backend, with `GenericLinkerConfig::dataBaseAddress`
pointed at the Vectrex's user RAM (`$C880`-`$CBEA`) and a start-up copy of initialized globals.

## The 6809 assembler encodes only the instructions `M6809Codegen.cpp` emits

Affects `src/codegen/m6809/M6809Assembler.cpp` (`--target=6809` and `6809-vectrex`), and so every
`asm { }` block on those targets. The assembler accepts the subset of the MC6809 instruction set
the code generator uses; real instructions outside it fail with "unsupported instruction". For
example, the memory-operand forms of `clr`, `inc`, `dec`, `tst`, `neg`, `com`, `lsr`, `asr`, `asl`,
`rol` and `ror` (`clr [0xC823]`) are rejected, so a runtime has to go through a register
(`clra` then `sta [0xC823]`). There is no `tests/isa/` manifest for the 6809 yet. Fixing it means
building that manifest from Motorola's MC6809 programming manual and encoding every entry.

## `--target=tms9900` has no run in `tests/run_tests.sh`

Affects `tests/run_tests.sh --target=tms9900`, which stops with a "compiles only" message
instead of running the shared C test programs. `tests/tms9900_sim.py` (a TMS9900 simulator
following MAME's `tms9900.cpp` semantics, with a TI-99/4A machine model) executes programs, and
`tests/run_ti994a_rt_tests.sh` runs the code-generation and runtime tests on it, but no
`check_tms9900()` wires it into `run_tests.sh`'s per-target dispatch, so the general C test
corpus isn't executed on this target. `long`/`long long` aren't implemented by this backend
(see `TMS9900Codegen.h`), so that corpus also needs a skip list for its wide-integer tests.

## `--target=tms9900` images larger than 8K run past the TI-99/4A's low memory expansion

Affects `--target=tms9900 --format=raw` output meant for a TI-99/4A. Code and data are placed
contiguously from `$2000` (`kTMS9900BaseAddress`), and the console's low memory expansion ends at
`$3FFF`; `$4000`-`$9FFF` holds peripheral ROMs, the cartridge port and memory-mapped I/O, not
RAM. The linker doesn't check the image size, so a program that grows past 8192 bytes links
without an error and can't run on the machine. Linking every `src/rt/ti994a/` library together
already comes to about 11.7K. `tests/tms9900_sim.py`'s TI-99/4A model refuses such an image.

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
own `z8000tbl.hxx`/`8000dasm.cpp` decode tables; and a small from-scratch Z8000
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
results (`ctests/test1`/`test2`/`test3` and `tests/z8000/*.c`).
`long`/`long long` multiply/divide isn't implemented at all (a
deliberate scope cut, not a bug - see `Z8000Codegen.cpp`'s own
`genWideMul()`/`genWideDivMod()` comment, matching the PDP-11 backend's
own identical cut for the same reason); every code path that would need
it throws a clear error instead of emitting wrong code. Remove this
entry once a suitable Python Z8000 emulator package is found (or
written) and a real `check_z8000()` is wired into the dispatch.

## `make test`'s 6502 cross-object test script breaks when `$(TARGET)` is a relative path

Affects `tests/run_m6502_cross_object_global_test.sh`. It takes a `path/to/rcc` argument and
stores it verbatim, then `cd`s into a fresh `mktemp -d` directory before invoking `"$RCC"`. The
root `Makefile`'s `test` target passes `$(TARGET)` = `build/bin/rcc`, a relative path, which no
longer resolves after the `cd`, so the script dies with `build/bin/rcc: No such file or
directory` before running any check. The fix is the one the other runtime-test scripts use:
resolve the argument to an absolute path (`RCC="$(cd "$(dirname "$RCC")" && pwd)/$(basename
"$RCC")"`) before the `cd`.

## `6502`'s wide-value zero-page scratch overlaps the Apple ][ Monitor's text window and cursor

Affects every Apple ][ program built with `--target=6502` that uses `long`/`long long` `*`,
`/` or `%`. `M6502Codegen.cpp` binds `wtmp` to `$20-$27` and `wtmp2` to `$28-$2F`, which the
wide multiply and divide routines overwrite; on an Apple ][ those cells are the Monitor's
WNDLFT/WNDWDTH/WNDTOP/WNDBTM/CH/CV/GBASL/BASL/BAS2L/H2/V2/MASK. After `y = x * 3L;`, running
the real Monitor ROM leaves WNDLFT = `$C3`, WNDWDTH = `$A6`, WNDTOP = 5, WNDBTM = 0, so later COUT,
VTAB, HOME and SCROLL calls compute screen addresses from garbage. `wbc` (`$18-$1F`) likewise
overlaps Applesoft's hi-res HGR_SHAPE/HGR_BITS/HGR_QUADRANT (`$1A-$1D`), so a wide operation between
`a2_hplot()` and `a2_hbkgnd()` changes the fill color. A fix needs an Apple ][ variant of
`M6502Codegen.h`'s `zeroPageBase()` that places the 48 bytes in cells the Monitor, Applesoft's
hi-res routines and ProDOS leave alone.

## `6502`'s frame stack starts in the Apple ][ input buffer and grows into its vectors and text screen

Affects every Apple ][ program built with `--target=6502`. `M6502Codegen.h`'s `frameStackBase()`
is `$0200` for this target, so locals and parameters live in the Monitor's GETLN input buffer
(`$0200-$02FF`), then page 3 (whose `$03D0-$03FF` holds the DOS/ProDOS warm-start and reset
vectors), then text page 1 (`$0400-$07FF`). `src/rt/apple2/apple2.c` saves and restores page 2
around every GETLN call, so line input is safe, but a program whose live frames reach `$03D0`
(about 470 bytes of locals and parameters) overwrites the reset vector, and one that reaches
`$0400` shares memory with the screen that COUT writes. A fix needs an Apple ][ variant of
`frameStackBase()` (or a linker-placed frame region after the program's own data).

## `5200` globals are placed in the cartridge ROM

Affects every `--target=5200` program with a writable global or `static` variable.
`M6502Codegen.cpp` emits each global as a `db`/`dw` in the same section as the code, and
`makeAtari5200Linker()` lays everything out from `--base` (`$4000-$B000`), inside the
cartridge window `$4000-$BFFF`, which is ROM on a real 5200. A store to such a global does
nothing: `int counter; int main() { counter = 5; return counter; }` returns 0 under
`tests/atari5200_sim.py`, which makes that window read-only (reported as `KNOWN global_in_rom`
by `tests/run_atari5200_rt_tests.sh`). The plain py65 runs in `tests/run_atari5200_tests.sh`
and `examples/6502-5200/` don't notice because they treat the whole address space as RAM.
Locals, parameters and the zero-page pseudo-registers are in RAM (`$0020-$004F` and the frame
stack from `$0300`) and work; `src/rt/atari5200/` keeps its state at fixed RAM addresses for
this reason. A fix needs a data section placed in the 5200's RAM through
`GenericLinkerConfig::dataBaseAddress`, clear of the frame stack, with initialized globals
copied there by the entry code.

## Array initializers reject a trailing comma

Affects `grammar/c/CParser.g4`'s `arrayInit` rule. `unsigned char k[4] = {1, 2, 3, 4,};` fails
with "syntax errors, not compiling" on every target, although C allows the trailing comma and
the same grammar's `enum` rule accepts one.

## `6502`'s zero-page pseudo-registers overlap the Atari 400/800 OS's own zero page

Affects every Atari 400/800 program built with `--target=6502` (the target `src/rt/atari400/`
and `examples/6502-atari400/` use). `M6502Codegen.h`'s `zeroPageBase()` is `$0000` for this target,
so the 48 bytes of pseudo-registers and wide-value buffers sit on `$00-$2F`, which the Atari OS
owns: `fp`/`sp` (`$0A-$0D`) are DOSVEC/DOSINI, so RESET and a return to DOS jump through rcc's frame
pointers; `aBase` (`$0E`/`$0F`) is APPMHI, which the screen handler checks when `atari_graphics()`
opens S:, so a graphics open can fail with "insufficient memory" depending on what `aBase` last
held; `wac` (`$10-$17`) covers POKMSK, BRKKEY and RTCLOK, which the vertical blank interrupt
increments 50-60 times a second, so a `long`/`long long` operation in progress can have its
operand changed under it; `wtmp`/`wtmp2` (`$20-$2F`) are CIO's ZIOCB copy, which every CIO call
overwrites. Found by reading the Atari OS memory map against `M6502Codegen.cpp`'s equates; not
reproduced on hardware or a full-system emulator (`tests/atari400_sim.py` models CIO and the
RTCLOK tick, not the OS's interrupt handlers). A fix needs an Atari 400/800 variant of `zeroPageBase()` in the user area `$80-$FF`, which
means a separate `--target` the way `5200` has one.

## `6502`'s frame stack starts on the Atari 400/800 OS's interrupt vectors and shadow registers

Affects every Atari 400/800 program built with `--target=6502`. `M6502Codegen.h`'s
`frameStackBase()` is `$0200` for this target, which on an Atari is the OS's page 2: the first
bytes of live frames are the interrupt vectors (VDSLST `$0200`, VKEYBD `$0208`, VVBLKI `$0222`, VVBLKD
`$0224`), so a call chain whose frames reach `$0208` makes the next keypress jump through a local
variable, and one reaching `$0222` (34 bytes) crashes on the next vertical blank. Deeper frames hit
the shadow registers the VBI copies from or into every frame (SDMCTL `$022F`, SDLSTL `$0230`,
PADDL/STICK/PTRIG/STRIG `$0270-$0287`, PCOLR/COLOR `$02C0-$02C8`), CH (`$02FC`), SIO's device control
block (`$0300-$030B`) and the IOCBs (`$0340-$03BF`). Under `tests/atari400_sim.py`, a program that
prints a line and draws one line through `atari400_gfx.lib` already has frames up to `$0219`,
past VKEYBD. A fix needs an Atari 400/800 variant of `frameStackBase()` (for example
`$0480-$06FF`, free when Atari BASIC and the floating-point package aren't in use) and so, like
the zero-page entry above, a separate `--target`.

## `6502`'s assembler rejects most implied-mode instructions in `asm { }`

Affects `--target=6502`, `2a03`, `5200` and `atari2600` (`src/codegen/m6502/M6502Assembler.cpp`).
Its implied-mode table holds only `rts`, `clc`, `sec`, `pha`, `pla`, `cli` and `sei`, so
`asm { php }`, `asm { nop }`, `plp`, `rti`, `brk`, `cld`, `sed`, `clv`, `tax`/`tay`/`txa`/`tya`,
`tsx`/`txs` and `inx`/`iny`/`dex`/`dey` fail with "M6502Assembler: unsupported instruction". A
runtime routine therefore can't save and restore the I flag with `php`/`plp`: `src/rt/oric/`'s
VIA functions use `sei`/`cli` and return with interrupts enabled. `--target=65c02` has the full
set.

## `6502`'s zero-page pseudo-registers and frame stack overlap the Oric ROM's page 0 and page 2

Affects every Oric-1/Atmos program built with `--target=6502` (the target `src/rt/oric/` and
`examples/6502-oric/` use) and started from BASIC with its ROM still running. `M6502Codegen.h`'s
`zeroPageBase()` is `$0000` and `frameStackBase()` is `$0200`, and the Oric Atmos manual ("Down
memory lane" and appendix 5) gives page 0 to the BASIC interpreter's pointers and page 2 to the
ROM's run-time variables (cursor position, CAPS and keyclick state among them). Under
`tests/oric_sim.py` a program that calls `oric_hires()`, `oric_text()`, `oric_print()`,
`oric_key_row()` and `oric_lprint()` already has frames up to `$0218`, and frames deeper than 256
bytes reach the VIA at `$0300`. Found by reading the manual's memory map against
`M6502Codegen.cpp`'s equates; not reproduced on hardware or a full-system emulator, since
`tests/oric_sim.py` models the VIA and AY but not the ROM. A fix needs an Oric variant of
`zeroPageBase()`/`frameStackBase()` placed in memory the ROM leaves alone (for example a frame
stack above the program and below `$9800`), and so a separate `--target` like `5200`.

## The BASIC frontend can't compile any string variable

Affects `src/frontend/basic/BasicFrontend.cpp`. A `$`-suffixed variable (`A$ = "X"`, `INPUT A$`,
`PRINT A$`) becomes a global named with its `$`, which `IRPrinter.cpp` prints verbatim and the IR
grammar rejects: `10 A$ = "X"` fails with "rcc's own generated IR does not parse ... token
recognition error at: '$'". Integer variables are unaffected. `src/rt/apple2/basic_apple2.c`'s
`__basic_input_str()` is tested by calling it from C for this reason.

## A pointer to `const` is itself treated as `const`

Affects `src/ast/BuildAst.cpp` (the `isConst` flag on parameters, locals and globals) and the
check in `src/ir/IRBuilder.cpp` that rejects assignment to a `const` name. `const` in
`const char *s` qualifies the pointed-to characters, but rcc marks `s` itself `const`, so
`s = s + 1;` fails with "assignment to 's' - it's declared 'const'" (confirmed on `--target=z80`
and `6502`). Indexing (`s[i]`) works, which is how the runtime libraries walk such strings.

## `--target=z80-sordm5`/`z80-mtx`/`z80-lynx` single-file `--format=raw` builds use plain `z80`'s entry and base

Affects `src/main.cpp`'s compile mode and `src/codegen/z80/Z80Codegen.cpp`'s `generate()`. These
targets use `Z80Codegen::Variant::Plain`, so `rcc --target=z80-sordm5 --format=raw file.c`
(without `--link`) emits plain `z80`'s `_start` at `$8000` with SP at `$FF00` instead of the
machine's own base and stack from `SordM5LinkerFactory.cpp`/`MtxLinkerFactory.cpp`/
`LynxLinkerFactory.cpp`; only the `--format=coff` then `--link` route produces the machine's real
layout. `z80-zx81` rejects the single-file route with an error instead.

## A character constant in a brace initializer list is a syntax error

Affects the C frontend (`grammar/c`). `unsigned char s[3] = {'H', 'E', 0};`, global or local,
fails with "syntax errors, not compiling" (confirmed on `--target=6502` and `8086`), while
`{72, 69, 0}` compiles; C allows any integer constant expression there.

## `tests/multidecl_array.c`/`tests/multidecl_scalar.c` fail on `--target=i386`/`i486`/`i586`/`cortex-m3`/`cortex-m4`/`cortex-m7`/`cortex-m33`

Affects `src/codegen/i386/I386Codegen.cpp` (and `src/codegen/i486/I486Codegen.cpp`/
`src/codegen/i586/I586Codegen.cpp`, which both inherit `I386Codegen::generate()` unchanged, so
they reproduce the identical failure) and `src/codegen/armm/ArmMCodegen.cpp` (`cortex-m3`/
`cortex-m4`/`cortex-m7`/`cortex-m33` - one backend, so all four reproduce it identically).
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

## cortex-m3/m4/m7/cortex-m33: a `dw` holding an address isn't relocated under separate compilation

Affects `src/codegen/armm/ArmMAssembler.cpp` and `src/linker/factory/ArmMLinkerFactory.cpp`
(one shared backend, so `cortex-m3`/`cortex-m4`/`cortex-m7`/`cortex-m33` all reproduce it).
`ArmMCodegen.cpp` stores a global array initialized with addresses (for example a table of
function pointers, `tests/func_ptr_table_literal.c`) as `g_table: dw fn_f+1, fn_g+1`. In object
mode the assembler emits those words with their object-relative values and no relocation
(`ArmMDialect::relocateWords` is off for this target), so after `--link` the table holds `0x1`/`0x11`
instead of the functions' linked addresses, and calling through it jumps to the wrong place.
A whole-program `--format=raw` build is unaffected. Fixing it needs an absolute-32-bit
relocation kind for `cortex-m3` (turn on `relocateWords` with a `relocAbs32` kind in its dialect and register
`RelocKinds::patchAbs32` in `ArmMLinkerFactory.cpp`), as `stm32` already does.

## `6502`'s frame stack starts on the BBC Micro MOS's page-2 vectors

Affects every BBC Micro program built with `--target=6502` (`--platform=6502-ssd`, `src/rt/bbc/`).
`M6502Codegen.h`'s `frameStackBase()` is `$0200` for this target, which on a BBC Micro is MOS's page
2 (BBC Microcomputer Advanced User Guide, section 11.3): `$0200-$0235` are the OS vectors (USERV
`$0200`, BRKV `$0202`, IRQ1V `$0204`, IRQ2V `$0206`, CLIV `$0208`, BYTEV `$020A`, WORDV `$020C`, WRCHV `$020E`,
RDCHV `$0210`, FILEV `$0212` through IND3V `$0234`), and `$0236-$02FF` the OS variables (OSBYTE &A6-&FF,
the TIME clock at `$0292`, buffer indices). Every interrupt goes through IRQ1V, and every MOS call
enters through a `JMP (vector)` (OSASCI and OSNEWL through OSWRCH's), so a frame that
reaches a vector breaks the next interrupt or call that uses it. Deeper frames reach page 3 (VDU
workspace `$0300-$037F`, cassette workspace, the keyboard buffer at `$03E0-$03FF`). Under
`tests/bbc_sim.py` with MOS 1.20's vectored entry points, `examples/6502-bbc/`'s hello world
already writes `$0200-$0205` and overwrites IRQ1V, so the first 100 Hz timer interrupt would jump
through a frame byte; a four-call recursive chain writes up to `$0225` and its next OSWRCH goes through
a garbage WRCHV. `tests/run_bbc_rt_tests.sh`'s `known_bug_frames_overwrite_irq1v` and
`known_bug_frames_overwrite_wrchv` reproduce both. Not reproduced on hardware or a full-system
emulator (none is installed, and the MOS ROM isn't distributed with this project). Pages 4-7
(`$0400-$07FF`) are the current language's workspace and free to a machine-code program that
doesn't return to BASIC, as is zero page `$00-$8F` (where rcc's pseudo-registers already sit), so a
fix needs a BBC Micro variant of `frameStackBase()` inside `$0400-$07FF` (1 KB, not the 1.5 KB
`$0200-$05FF` gives) and so, like the Atari 400/800 entry above, a separate `--target`.

## `6502`'s zero-page pointer register `ptr` is the Commodore 64's 6510 I/O port

Affects every Commodore 64 program built with `--target=6502` (`--platform=6502-prg`,
`src/rt/c64/`, `examples/6502-c64/`). `M6502Codegen.h`'s `zeroPageBase()` is `$0000` for this target,
so `ptr` is `$0000`/`$0001`, which on a C64 is not RAM but the 6510's on-chip I/O port (Mapping the
Commodore 64, locations 0 and 1): `$0000` is the port's data direction register and `$0001` the port,
whose bits 0-2 (LORAM/HIRAM/CHAREN) switch the BASIC ROM, KERNAL ROM and I/O in and out. Every
Local/Param access and every pointer dereference sets `ptr` and then indirects through it with
`LDA (ptr),Y`/`STA (ptr),Y`, and the CPU reads `$0000`/`$0001` from the port, not from RAM: the high
byte comes back as the output latch on the bits the low byte (just written to the direction
register) made outputs and as the input lines on the rest, so the access goes to the wrong page.
Writing a pointer's bytes there can also switch the KERNAL ROM out (HIRAM low) or the I/O area out
(CHAREN low), and the KERNAL's IRQ handler rewrites `$0001` every 1/60 s (cassette motor control,
`$EA61-$EA79`). Under `tests/c64_sim.py` with the port modeled, `examples/6502-c64/`'s hello world
prints `$18 $A0 $8D $09 O` instead of `HELLO, WORLD!` (input lines LORAM/HIRAM/CHAREN and cassette
sense high, the rest low), or nothing between the clear-screen and the RETURN (all input lines
high). `tests/run_c64_rt_tests.sh`'s `known_bug_ptr_on_6510_port` and
`known_bug_ptr_on_6510_port_any_inputs` reproduce it. Not reproduced on hardware or VICE (neither
is installed, and the KERNAL ROM isn't distributed with this project). A fix needs a C64 variant of
`zeroPageBase()` clear of `$0000`/`$0001`, such as `$02-$31` (unused or BASIC's working storage, free to
a program that doesn't return to BASIC), and so, like the Atari 400/800 entries above, a separate
`--target`.

## `6502`'s frame stack starts in the Commodore 64 KERNAL's page-2 and page-3 work area

Affects every Commodore 64 program built with `--target=6502`. `M6502Codegen.h`'s
`frameStackBase()` is `$0200` for this target, and frames grow up through memory the KERNAL uses
(Mapping the Commodore 64 / Programmer's Reference Guide memory map): `$0200-$0258` is BASIC's input
buffer BUF (unused unless the program returns to BASIC), but `$0259-$0276` are the KERNAL's logical
file tables LAT/FAT/SAT, `$0277-$0280` the keyboard buffer KEYD that the IRQ's keyboard scan fills,
`$0281-$02A6` KERNAL variables (MEMSTR/MEMSIZ, COLOR `$0286`, HIBASE `$0288`, XMAX `$0289`, the KEYLOG
vector `$028F-$0290` that every decoded keypress jumps through, RS-232 state), `$0314-$0315` the IRQ
vector CINV taken 60 times a second, `$031A-$0333` the vectors every OPEN/CLOSE/CHKIN/CHKOUT/CLRCHN/
CHRIN/CHROUT/STOP/GETIN/CLALL/LOAD/SAVE call jumps through, `$033C-$03FB` the cassette buffer, and
from `$0400` the default screen memory, so live frames past 512 bytes are on screen. (`$02A7-$02FF`
and `$0334-$033B` are unused.) Under `tests/c64_sim.py` with the real jump table and vectors, a
function with a 280-byte local array overwrites CINV and the next interrupt jumps through it; 320
bytes overwrites IBSOUT and the next CHROUT does; 160 bytes overwrites KEYLOG and the next keypress
does; 130 bytes of live locals gets a keypress written into them through KEYD (and the key itself
is lost if a frame then writes over it); and 120 bytes after an OPEN wipes the file's LAT entry,
so CHKOUT fails with FILE NOT OPEN. `tests/run_c64_rt_tests.sh`'s `known_bug_frames_overwrite_*`
and `known_bug_keypress_corrupts_frame` reproduce each. Not reproduced on hardware or VICE. `$C000`-
`$CFFF` is 4K of RAM that neither BASIC nor the KERNAL uses, so a fix needs a C64 variant of
`frameStackBase()` there and, like the zero-page entry above, a separate `--target`.

## `6502`'s frame stack starts in the VIC-20 KERNAL's page-2/3 work area and runs into unpopulated memory

Affects every VIC-20 program built with `--target=6502` (`--platform=6502-prg`, `src/rt/vic20/`,
`examples/6502-vic20/`). `M6502Codegen.h`'s `frameStackBase()` is `$0200` for this target. The
VIC-20 KERNAL's page 2 and 3 have the same layout as the C64's (Lee Davison's commented VIC-20 ROM
disassembly, and the VIC-20 Programmer's Reference Guide memory map): `$0200-$0258` is BASIC's
input buffer, then the logical file tables LAT/FAT/SAT (`$0259-$0276`), the keyboard buffer KEYD
(`$0277-$0280`) the IRQ's keyboard scan fills, MEMSTR/MEMHIGH, COLOR, HIBASE, the KEYLOG vector
(`$028F`) every decoded keypress jumps through, RS-232 state, the IRQ vector CINV (`$0314`) taken 60
times a second, the vectors every OPEN/CLOSE/CHKIN/CHKOUT/CLRCHN/CHRIN/CHROUT/STOP/GETIN/CLALL/
LOAD/SAVE call jumps through (`$031A-$0333`) and the cassette buffer (`$033C-$03FB`). On an
unexpanded VIC-20 (and one with only 8K or more of expansion) `$0400-$0FFF` has no RAM at all (the
3K expansion area; the KERNAL's RAM test starts at `$0401`), so frames past 512 bytes are written
nowhere and read back as whatever is on the bus. Under `tests/vic20_sim.py` with the real jump
table, vectors and unexpanded memory map, ten nested 34-byte frames overwrite CINV and the next
interrupt jumps through it, five overwrite KEYLOG and the next keypress does, four after an OPEN
wipe the file's LAT entry so CHKOUT fails with FILE NOT OPEN, and 21 lose their locals in
`$0400-$04C9`; `tests/run_vic20_rt_tests.sh`'s `known_bug_frames_overwrite_cinv`,
`known_bug_frames_overwrite_keylog`, `known_bug_frames_overwrite_file_table` and
`known_bug_frames_reach_unpopulated_ram` reproduce each. Not reproduced on hardware or VICE
(neither is installed, and the KERNAL ROM isn't distributed with this project). rcc's zero-page
registers at `$00-$2F` do not collide: the VIC-20's 6502 has RAM at `$0000`/`$0001` (no 6510 port), and
`$00-$8F` is BASIC's work area, which no KERNAL routine from `$E500` up touches. The only free RAM on
an unexpanded machine is the program area itself (`$1000-$1DFF`), so a fix needs a VIC-20 variant
of `frameStackBase()` placed by the linker after the program's own data (or at the top of the
program area, below the screen at `$1E00`) and so, like the C64 entries above, a separate
`--target`.

## A Commodore 64 or VIC-20 PRG from rcc can't be started with RUN

Affects `--platform=6502-prg` programs linked at `--base=2049` (`$0801`, `examples/6502-c64/`) or
`--base=4097` (`$1001`, `examples/6502-vic20/`). `PrgFormat.cpp` writes the load address and the
linked machine code with no BASIC line in front of it, so after `LOAD"MAIN",8` (or VICE's
`-autostart`, which loads and types RUN) BASIC interprets the machine code as program text. The
program has to be started with `SYS 2049` (C64) or `SYS 4097` (VIC-20) instead. A fix needs the
linker or the PRG writer to put a one-line `SYS` stub (a BASIC line `10 SYS 2061`, or `SYS 4109`
on the VIC-20) at the load address ahead of `_start`.

## `c64_kernal()` jumps to the wrong address when `rt_vec` lands at the end of a page

Affects `src/rt/c64/c64.c`'s `c64_kernal()`, and through it every `c64_sys.lib`/`c64_file.lib`/
`c64_iec.lib` wrapper and the PLOT/SCREEN/READST wrappers in `c64.lib`. It calls the KERNAL with
`jmpi g_rt_vec` (`JMP ($xxxx)`), and the NMOS 6502 fetches the high byte of an indirect `JMP`
whose pointer is at $xxFF from $xx00 instead of the next page (MOS MCS6500 programming manual,
JMP indirect). rcc places globals one after another with no alignment, so whether `rt_vec` lands
on $xxFF depends on the size of everything linked before it: when it does, every KERNAL call
through `c64_kernal()` jumps to a wrong address. Found by reading the code, not reproduced (the
current test programs don't put `rt_vec` there). `src/rt/vic20/vic20_kernal.c` avoids it by
calling a three-byte `JMP addr` instruction it builds in a global; `c64.c` needs the same.

## `6502` zero-fills a local array one element at a time

Affects `--target=6502` (and the targets sharing `M6502Codegen.cpp`). `IRBuilder` gives an
uninitialized local array an all-zero initializer (`local unsigned char b[4] = {0, 0, 0, 0}` in
`--dump-ir`), and the 6502 code generator stores each element with its own address computation,
about 28 bytes of code per element: `int f() { unsigned char b[600]; ... }` compiles to a 17.7KB
program and a 60-byte array to about 1.9KB. On a machine with little RAM this decides whether a
program fits at all (an unexpanded VIC-20 has 3583 bytes for the whole program). A loop over the
frame slot, or no fill for an array with no initializer, would make the size independent of the
array length.

## `tests/run_m6502_cross_object_global_test.sh` fails when given a relative rcc path

`make test` passes `build/bin/rcc` (relative), and the script `cd`s into a temporary directory
before running it without first making the path absolute, so every compile fails with "No such
file or directory" (exit status 127). Passing an absolute path works and all its checks pass. The
other `tests/run_*_rt_tests.sh` runners resolve the path with `cd "$(dirname "$RCC")" && pwd`
before changing directory.

## `src/generated/CParser.cpp`'s `condExprSempred()` triggers `-Wunused-parameter`

Affects `src/generated/CParser.cpp`'s `condExprSempred(CondExprContext
*_localctx, size_t predicateIndex)` - ANTLR's C++ target emits this
helper (one of the generated semantic-predicate dispatchers for
`condExpr`'s operator-precedence alternatives) with a `_localctx`
parameter the generated body never reads, so `-Wall -Wextra` flags it.
Pre-existing in the checked-in `src/generated/CParser.cpp`, independent of the grammar's current
`const`-qualifier handling, masked day to day by `make`'s incremental object-file caching, which
means the warning doesn't resurface on every build. Not fixed here: `src/generated/` is machine output from
`scripts/generate-grammars.sh` (see the root `Makefile`'s own header
comment), never hand-edited, so the real fix has to be either an
upstream ANTLR C++-target template change or a build-level
`-Wno-unused-parameter` carve-out scoped to `src/generated/` alone -
out of scope for whatever grammar change happens to be the one that
next forces a rebuild of this file.

## `z80-lynx` has no video RAM write primitive, default CRTC register table, or symbolic keymap

`src/rt/lynx/` (the Camputers Lynx runtime) covers the Motorola 6845 CRTC's own register-select/
data ports (`$86`/`$87`), the 6-bit sound DAC (`$84`), and a raw 10-line keyboard-matrix read
(`$080`-`$980`), all confirmed from MAME's own machine driver
(`src/mame/camputers/camplynx.cpp`). Left out:

- Any primitive that writes to video RAM. The Lynx reaches video RAM only by bank-switching one
  of eight 8K windows via its own paging register (port `$7F`); `camplynx.cpp`'s own `port7f_w()`
  resolves each bank code to a different, non-contiguous set of physical RAM windows (several of
  which leave some or all of the Z80's own address space unwritable), and decoding that well
  enough to pick a safe, working video RAM write sequence wasn't attempted - see
  `src/rt/lynx/lynx.h`'s own header comment. `LynxLinkerFactory.cpp` links at `$6000` using only
  the one bank code confirmed safe at power-on reset (plain RAM, no video access).
- Any default 6845 register table. The CRTC's own screen timing is entirely soft-programmed by
  whatever ROM/software sets it up; there's no fixed hardware default to poke in its place, so
  `lynx_crtc_write_reg()`/`lynx_crtc_select()`/`lynx_crtc_write()` are raw register access only,
  with no console/text output built on top.
- A symbolic keymap. `camplynx.cpp`'s own `INPUT_PORTS_START(lynx48k)` block has the real per-bit
  key assignments, but transcribing all ten lines wasn't done here, so `lynx_kbd_line()` returns
  each line's raw matrix byte, undecoded.

Add each once decoded/transcribed from that same MAME source.

## The C grammar rejects an assignment target wrapped in redundant parens

Affects the C grammar/parser (`grammar/c/CParser.g4`/`src/generated/CParser.cpp`). An assignment whose left-hand side is a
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

`tests/run_tests.sh --target=avr` fails this test: `// EXPECT: 33`, gets 33 via `r16=58 r17=00` misread (wrong value entirely,
not just a wrong address read back consistently - see the test's own header comment on why it
checks the real pointer stride directly for exactly this reason). Likely the same family of
non-power-of-two (`sizeof(struct Three) == 3`) element-stride index-scaling issue other targets
have hit, but not yet confirmed to be the identical root cause - not root-caused for `avr`
specifically. Not in `tests/run_tests.sh`'s `is_known_unsupported()` skip-list yet.

## A C variable literally named `local` fails to compile on every target

Any program
with a variable, parameter, array or function named `local` (e.g. `int local = 5;` or
`int local() { return 3; }`, confirmed for a function on `8080` and `pic18`) fails
on every target with `internal error: rcc's own generated IR does not parse
against grammar/rccir/RccIRLexer.g4 + grammar/rccir/RccIRParser.g4 (... mismatched
input 'local' expecting IDENT)`, even without `--dump-ir` - rcc always round-trips
its own generated IR text through that grammar as an internal consistency check.
`local` is a reserved keyword in `grammar/rccir/RccIRParser.g4` (a `Local` slot's
own textual IR form), so `IRPrinter.cpp` prints an identifier named `local`
indistinguishably from that keyword, and the grammar then refuses to parse it
back as a plain `IDENT`. `tests/i286/pointers_structs.c` avoids it by naming its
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

`Pdp10Codegen.cpp`'s wide `Assign` pops
the stored words off its stack and leaves nothing as the expression's value, so
`long a; long t; t = (a = 70000) + 1;` computes `t` from whatever the stack held instead of
70001 (`--target=pdp10` returns the wrong branch of `if (t != 70001)`). The same happens when
`--optimize`'s local CSE turns a repeated wide expression into an assignment to a temporary
inside a comparison. Other backends that keep wide values on a stack the same way haven't been
checked. `pdp11` leaves the assigned words on the stack as the value and discards a wide
expression statement's value in `ExprStmt` (`tests/pdp11/wide_assign_value*.c`).

## `z80-msx2`'s VRAM primitives can't reach the V9938's full 128KB range

The V9938/9958 VDP has up to 128KB of VRAM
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

The script sources `tests/run_tests.sh`
only up to a `^target_sources=()` line (an `awk` cut) to get the `check_<target>()` functions,
but `tests/run_tests.sh` has no such line, so the whole script is sourced: it runs every
`tests/*.c` and `tests/<target>/*.c` file for the target and exits before the
`case "$TARGET"` dispatch, so `ctests/test1/test1.c` (and test2/test3) never runs. Affects every
target.

## No verified Jupiter Ace emulator to run `z80-ace` examples/tests against

MAME's `ace` driver and the
standalone Ace emulators for this platform (xAce, SpudACE, EightyOne) have
no confirmed scriptable/headless mode this project could drive from a test script the way
`z80-python` drives every other `z80` example - none advertise a documented command-line batch
mode or scripting API, unlike MAME's own `-listxml`/general automation support for drivers that
do. `tests/run_ace_rt_tests.sh` and `examples/z80-ace/test.py` instead run `src/rt/ace/`'s own
compiled output on `z80-python` (a real, independent Z80 core, not the Ace's own hardware),
checking the exact memory/port sequence `ace.h` documents rather than byte-identical Ace ROM/
hardware behavior - the same confidence limit `docs/platforms.md`'s own `z80-zx81`/`z80-mtx` entries
already carry for the same reason. Not fixed; would need a verified scriptable Ace emulator to
close.

## No verified RP2350 emulator to run `cortex-m33`/`examples/cortex-m33-rp2350` against

Neither QEMU nor Renode has a machine/platform definition for the RP2350 (as on a Raspberry
Pi Pico 2): QEMU's `qemu-system-arm` has no `rp2040`/`rp2350`-class board, and Renode isn't
installed and no RP2350 `.repl` ships with it upstream. `tests/run_tests.sh` has no
`check_cortex_m33()` as a result - `cortex-m3`/`cortex-m4`/`cortex-m7`/`cortex-m33` are
each only ever compiled, never executed, by anything in this project (only `cortex-m3` itself has
a `check_cortex_m3()`, and that one compiles a vector table and just confirms it assembles, never
runs it on real or emulated hardware either). `examples/
cortex-m33-rp2350`'s own `test` target only confirms its build output (`main.raw`/`main.uf2`)
exists. Would need a verified RP2350 (or at least ARMv8-M Mainline) emulator to close.

## `cortex-m33`'s UART0 baud rate is only as accurate as the caller's `clkHz`

`rp2350_uart_init()` computes PL011's
IBRD/FBRD divisor from a `clkHz` the caller supplies, because this runtime library never
configures RP2350's clock generator (XOSC/PLL) - deliberately out of scope, see
`rp2350.c`'s own header comment. On real hardware fresh out of reset, clk_peri (UART0's clock
source) runs off the unconfigured ring oscillator, whose frequency the datasheet doesn't pin
down tightly, so `examples/cortex-m33-rp2350/main.c`'s `CLK_HZ` (12MHz) is a typical value, not
a guaranteed one; the actual UART0 baud rate on a given chip may differ from the requested 9600
by whatever the real ring-oscillator frequency differs from 12MHz. Not fixed; would need this
runtime to configure the XOSC/PLL to a known frequency first, which is itself out of scope (see
above).

## `--target=cp1610-intv` cartridge images have no EXEC header

A real Intellivision runs the EXEC ROM first,
which reads a cartridge header at `$5000` (pointers to the MOB/GRAM picture tables, the program
start address, the title and a flags word - see the Intellivision wiki's Hello World Tutorial).
`CP1610IntvLinkerFactory.cpp`'s entry sequence instead puts code (`mvii 752,r6` / `jsr r5,main`
/ `hlt`) at `$5000`, so the EXEC misreads it and the program never starts on a console or a
full-system emulator such as jzIntv. The image runs on `tests/cp1610_sim.py --machine=intv`,
which starts execution at `$5000` directly. Not fixed; needs an entry object that lays out the
header and gives its start address as the entry point.

## `--target=cp1610-intv` places global variables in cartridge ROM

The linker lays every global (and the
`__w0`-`__w3`/`__v0`-`__v3`/`__dsign`/`__ssign` scratch cells `CP1610Codegen.cpp` uses for
`long` arithmetic and signed division) out after the code, inside the `$5000` cartridge ROM
window, so a store to a global is lost on real hardware. Constant data that is only read
(string literals, `const` tables) works. `tests/cp1610_sim.py --machine=intv` stops with
"write to cartridge ROM" when a program does this, which is why `tests/run_tests.sh
--target=cp1610-intv` doesn't run the generic tests. Not fixed; needs writable data placed in
System RAM (`$02F0-$035F` is free besides the stack) or Scratchpad RAM (`$0100-$01EF`, 8 bits wide)
and initialized by the entry code.

## `--link` reads z8000, riscv32 and riscv64 COFF objects as raw images

`detectFileFormat()` in
`src/fileformat/FileFormat.cpp` recognizes a COFF object only by a machine ID listed in its
`kKnownCoffMachines`; `kZ8000CoffMachine` (0x8000), `kRiscv32CoffMachine` (0x5256) and
`kRiscv64CoffMachine` (0x5236) are missing, so `--link` treats their `--format=coff` objects as
raw bytes and fails with "undefined symbol 'fn_main'". ELF objects for these targets link.
Not fixed.

## `sm83-gameboy` has no cartridge bank-switching support

A deliberate scope cut, not a defect: `src/fileformat/gameboyrom/GameboyRomFormat.h` and
`src/codegen/sm83/SM83GameboyEntry.h` only produce/accept a fixed 32KB "ROM ONLY" (cartridge
type `$00`) image - a program over 32768 bytes is a link/write error, not truncated or
bank-switched. A memory bank controller (MBC1/MBC2/MBC3/MBC5/...) would need a `SM83Codegen`
variant that can address a switchable `$4000`-`$7FFF` window, a linker that places code/const
data across banks, and a format writer that stamps the real cartridge-type/ROM-size bytes for
whichever MBC is in use - none of that exists here.

## No verified SNES emulator to run `w65816`/`examples/w65816-snes` against

Neither a scriptable `snes9x` build nor any `pip3`-installable SNES core exists in this
project's environment (checked directly: `snes9x` is a GUI-only macOS app with no CLI/headless
mode; no package equivalent to `py65` covers the 65816). `tests/w65816_sim.py` - a from-scratch
65816 CPU core, not a hardware simulator - covers exactly `W65816Codegen.cpp`'s own
generated-instruction subset, so `tests/run_tests.sh --target=w65816` and `tests/w65816/*.c` do
execute and pass, but `examples/w65816-snes`'s `test` target cannot run the ROM (no PPU/DMA/
joypad model) - it only confirms the ROM's structural validity (size, header, checksum, reset
vector). Not fixed; needs a verified, scriptable SNES emulator.

## `w65816` globals and the software call-frame/hardware stack share one fixed 8KB WRAM budget

Globals and the software call-frame stack are confined to the 8KB WRAM mirror at bank 0's low
page, with no DBR-based bank switching. `W65816LinkerFactory` rejects a link that would leave
less than its stack-headroom constant free for the stacks, but has no real stack-depth analysis,
so a deep call chain or large local array can still overrun it at runtime - the same category of
limitation every other fixed-budget 6502-family target here has (`6502`, `65c02`, `sm83-gameboy`,
`avr`, `stm8`, `pic16`, `pic18`). Not fixed.

## `w65816` has no HiROM, multi-bank, SRAM or SPC700/audio support

Single 32KB LoROM bank only, no bankswitching, no cartridge SRAM - out of scope by design. No
SPC700 driver/sound engine at all (a separate coprocessor with its own instruction set this
compiler doesn't target); `src/rt/snes/snes.h` documents the four raw APU communication ports
provided instead of a real audio driver. Not fixed; each would need real new work this backend
doesn't have.

## `--format=a2boot`'s GCR nibble decode low-2-bits limitation (previously several more serious bugs, all now fixed)

`--platform=6502-a2boot` is a self-booting Apple ][ disk image
with no DOS 3.3/ProDOS filesystem (see `docs/platforms.md`'s own `a2boot` entry). The boot
sector `buildApple2BootSector()` generates (`src/bootloader/apple2/Apple2BootSector.cpp`) reads
342 raw GCR nibbles per sector and has to reconstruct them into 256 real bytes: a 6-and-2 GCR
decode of each nibble, a running XOR to undo the on-disk dewhitening, and a de-interleave of 86
"secondary" bytes (each nibble-encoding 3 data bytes' low 2 bits) against 256 "primary" bytes
(each nibble-encoding one data byte's high 6 bits). This was written from the textbook
description of the classic Apple 6-and-2 algorithm, not from running it against real Disk II
hardware/timing or a byte-level trace of a known-good ROM, and this repo's own Apple II
simulator (`tests/apple2_sim.py`) explicitly doesn't model the Disk II controller's
`$C0E0`-`$C0EF` soft switches, so nothing here can execute or verify the real nibble protocol on
its own (MAME can, and was used across several sessions - see below). As of the fixes below,
confirmed end-to-end correct under MAME (`apple2e`) for a real multi-sector `kunix` boot image:
every sector lands at the right destination with the right content, down to the one remaining,
deliberate limitation (low 2 bits of every byte - see this entry's own last paragraph).

Two bugs in this were found and fixed this session, both confirmed directly against a real
341-0027-a Disk II boot PROM dump running in MAME (`apple2e`), using `py65` for an authoritative
disassembly of the ROM's own bytes:

- The 256 primary nibbles were decoded in reverse order (byte 255 first, byte 0 last).
  MAME's own encoder (`src/lib/formats/ap2_dsk.cpp`'s `a2_16sect_format::load()`, fetched and
  read verbatim this session) processes them forward (byte 0 first), the real DOS 3.3/ProDOS
  standard - confirmed by encoding a known program through MAME's exact algorithm and observing
  it then decode correctly, byte-for-byte, through this fixed boot sector. Didn't fail any
  GCR/checksum check (so the boot sector "succeeded" procedurally either way) - just silently
  wrote every loaded sector's bytes to memory in reverse order.
- Byte 0 of the generated sector was real code (the `sei` that starts `_start`), but the real
  ROM's own boot routine (traced directly via `py65`) reads *that exact byte* as a sector count
  for its own built-in multi-sector read loop before ever jumping to `$0801` (not `$0800`) to run
  what's there. `sei`'s opcode, 0x78 (120 decimal), told the real ROM to load 120 sectors off a
  16-sector track, which it can never do, hanging the ROM forever before this boot sector's own
  code ran even once - confirmed via MAME CPU-PC tracing, frozen inside the ROM itself for 90+
  real seconds. Fixed by reserving byte 0 for a real `sectorCount + 1` prefix (the ROM's own
  sector-count byte) and shifting the actual code to assemble from `$0801`, one byte short of the
  sector's 256-byte budget.

Two more bugs were found and fixed in a later session, both confirmed via a MAME Lua memory-read
tap installed directly on the real Q6L data latch (`$C0EC`), which records every byte the CPU
actually reads off the emulated disk controller, in order - a strictly stronger diagnostic than
tracing PC alone, since it shows what the hardware handed the running code rather than just where
that code got stuck:

- The real GCR address field is 4 fields, each 4-and-4 encoded as 2 bytes, in this order: volume,
  track, sector, checksum (confirmed against MAME's own encoder, `src/lib/formats/ap2_dsk.cpp`'s
  `a2_16sect_format::load()`) - not just a bare 2-byte sector number immediately after the D5 AA
  96 prolog. This boot sector's own address-field decode read the first 2 bytes (the volume
  field, always 0xFE on a real disk) as if it were the sector number, which never passed the
  in-range check, so the search restarted forever without this boot sector ever reaching a data
  field at all - this *was* the "still hangs in MAME" issue the previous session's own note above
  described, now root-caused rather than just observed. Fixed by skipping the volume and track
  fields (4 bytes) before decoding the sector number.
- With that fix alone, the boot sector could read sectors, but "remaining" (its own
  sectors-left countdown) is a bare counter, not a record of *which* sector numbers have been
  seen: it's satisfied just as well by re-accepting an already-read sector as by reading a new
  one. Confirmed via the same tap. If one physical sector's own search+decode+copy pass takes
  longer than the gap to the next *new* sector passing under the head, the boot sector finishes
  processing just in time to see an already-read sector come back around, re-accepts it, and
  never reaches the sectors it skipped - empirically, only 2 of 15 sector destinations ever
  received real data, the rest staying at their power-on RAM pattern. Fixed by adding a 15-slot
  "seen" table (zero page) that's checked, and set, before a sector is accepted a second time.

With both fixes, this boot sector reads all of its sectors exactly once and jumps to the loaded
program - but under MAME, the data copied to memory still wasn't right, even accounting for the
already-known low-2-bits limitation below: comparing against the real GCR nibble stream (captured
with the same Q6L tap) showed occasional raw bytes equal to 0xD5/0xAA appearing where only valid
6-and-2-encoded data nibbles should be possible by the protocol's own design (those two values are
specifically excluded from the 64-entry valid-byte set to make prologs unambiguous) - meaning this
boot sector's own 342-nibble read loop was losing alignment with the real nibble stream partway
through. `tests/apple2_a2boot_sector_decode_test.py` (added the same session as the two fixes
above - a behavioral test of this boot sector's own machine code on py65, fed a synthetic but
protocol-accurate GCR stream built from this project's own from-scratch 4-and-4/6-and-2 encoder)
passed cleanly even then - the decode *logic* reconstructed every sector correctly, including
deliberately repeated sector reads that exercise the dedup fix above, whenever the nibble stream's
own *timing* was CPU-paced (each byte served the instant it's read, with no independent clock of
its own) rather than disk-paced. That mismatch - passing under CPU-paced timing, failing under
MAME's own disk-paced timing - pointed straight at a real speed problem, not a logic bug, and was
confirmed by directly counting py65 CPU cycles per nibble read against the real Disk II's own
fixed data rate (4us/bit * 8 bits at ~1.023MHz Apple II clock, roughly 32 cycles/nibble): this
boot sector's original GCR decode (`decodeByte`, linear-searching a 64-byte table) cost up to
~640 cycles for one nibble, averaging ~514 - roughly 16x too slow to keep up with a real spinning
disk, so by the time it thought it was a few dozen nibbles into one sector's data field, the real
disk had already rotated into a completely different part of the track.

Fixed across several rounds of optimization, each re-measured the same way (counting py65 cycles
per nibble against a protocol-accurate stream, then re-verifying in MAME):
- Replaced the 64-entry linear search with a dense, directly-indexed 128-entry lookup table
  built once in zero-page RAM at startup (`buildGcrRam`) - the same trick the real Disk II boot
  PROM itself uses (disassembled this session via `py65`): O(64) paid once instead of per nibble,
  turning every decode into a single indexed load.
- Inlined `readByte`/decodeByte directly into `secLoop`/`primLoop` (the two hot, 342-nibble/sector
  loops) rather than calling them, removing their own ~24-cycle/nibble JSR/RTS round-trip - kept
  as real shared subroutines everywhere else (searchAddrProlog/searchDataProlog/skipVolTrack/the
  sector-number decode), where the call overhead matters far less.
- Removed the GCR table's own `and #0x7F` bit-7 strip from the hot loops' inlined decode by
  indexing the same 128 physical bytes from the opposite end (`gcrRamRead = 152`, vs
  `gcrRam = 24` for the one-time build): `gcrRamRead + X` for a raw byte `X` (always 0x80-0xFF)
  wraps mod 256 straight to the same bytes `gcrRam + Y` filled for `Y` = 0-127, with no masking
  instruction needed at all. This dropped `primLoop`'s own per-nibble cost from 34 cycles,
  *consistently*, every iteration, to exactly 32 - the last 2 cycles standing between this boot
  sector and the real budget.

None of this touched this boot sector's own byte budget in the wrong direction - the dense-table
rebuild is a net few bytes smaller than the linear search once gcrTable's own 64 entries are
pre-stripped of bit 7 (never needed in full once nothing searches them linearly anymore), and the
inlining is close to break-even once JSR/RTS are counted. A few other instructions were
restructured to recover the handful of bytes the dense table's own build loop still needed
(counting loops down via `dex`/`bpl` instead of up via `inx`/`cpxi`/`bne`, `inc` instead of
`lda #1`/`sta` for the already-seen flag, `stx zp,Y` instead of `txa`/`sta abs,Y` to fill the
dense table without a spare register hop) - see the file's own comments at each site.

Even after all of that, MAME still produced wrong data - but now byte-for-byte *consistent* with
one specific program sector's own real bytes, just at the wrong destination. That was the second,
independent bug, not a timing one at all: `Apple2BootDisk.h`'s own header comment claimed this
format's `.dsk` container has "no interleave applied at the container level", so physical sector
N's data always comes from this file's own byte offset N*256 - true of a literal/raw write to a
real floppy, but **not** of MAME's own `a2_16sect_format::load()` (`src/lib/formats/ap2_dsk.cpp`,
read directly this session), which applies the real, historical DOS 3.3 sector-skew table
(`dos_skewing[]`) when turning this flat file into a GCR track, for real hardware's own read-speed
reasons - meaning physical sector N's data field actually comes from this file's sector
`dos_skewing[N]`, not sector N. Confirmed directly: with the speed fixes above in place but before
this one, a MAME run showed physical sector 13's own destination holding byte-for-byte exactly
correct data for the program's own logical sector 1 - and `dos_skewing[13] == 1`, confirming the
mechanism precisely. Fixed in `Apple2BootDiskWriter::write()`/`Apple2BootDiskReader::read()`
(`src/fileformat/apple2boot/Apple2BootDisk.cpp`), not the boot sector itself: the writer now
places program sector k at file sector `dos_skewing[k]` rather than sector k directly, so that
whatever MAME's own skew-on-encode does to it lands physical sector N's data back at file sector
N - keeping the boot sector's own long-standing assumption (no skew table of its own, ever) true
in practice as well as in theory. `tests/apple2_boot_format_test.cpp`'s
`testWriterAcceptsMaxSizeProgram`/`testWriterReaderRoundTripsThroughSkew` cover this directly.

Confirmed end to end in MAME after all of the above: every one of 15 data sectors of a real
`kunix` stage-1 program landed at the right destination holding the right bytes (masked for the
low-2-bits limitation below), `remaining` reached 0, and the boot sector jumped to the loaded
program. (What happens after that jump - stage 1's own further disk access to load stage 2 from
another track - is `kunix`'s own, separately-tracked concern, not this format's.)

Also still true, unaffected by any fix above: the 86 secondary bytes' low-2-bit payload is read
and folded into the running XOR to stay in sync with the 342-byte stream, then discarded rather
than reassembled into the final bytes - every byte this boot sector loads still has its low 2 bits
wrong (always 0) even where everything else about the decode is bit-exact.

## No verified Sun-2 emulator is available for the `68010-sun2` target

No verified emulator exists for a Sun-2 (MC68010, Multibus) machine, so `tests/run_tests.sh`'s
`check_68010_sun2()` compiles only, the way `check_m32c()`/`check_r32c()` do - `68010-sun2`
program correctness beyond "the compiler and assembler accept it" is unverified. Two emulator
candidates were checked:

The original TME (`tme-0.8`, MIT) configures but fails to build: `configure.in`'s host-specific
code (`misc_hosts`) is keyed to `i386`/`x86_64` only, so any other host (including arm64 macOS,
what GitHub Actions' `macos-latest` runners are) falls through to a `"no"` module that doesn't
actually exist in the tarball - `misc-host.c:6:10: fatal error: 'libtme/host/misc-no.c' file not
found`. This would reproduce in this project's own macOS CI runner, not just locally.

The maintained fork (`phabrics/nme`, actively committed as of Oct 2026) explicitly supports
Darwin and Sun-2/Sun-3/SPARC/UltraSPARC, and `autoreconf -fi` runs clean with this project's CI
toolchain. It is not verified further: its `configure` unconditionally requires building a
sibling `libopenvpn` package first, even with no networking/tun/openvpn feature selected.

This entry stays until `phabrics/nme` (or another emulator) is confirmed to build and run a
Sun-2 machine description headlessly in CI.

## `tests/dump_output_collision_test.py`'s `test_out_is_dump_asm_file` fails: the refused `--out` still leaves the dump file on disk

`src/main.cpp`'s `compileOneFile()` writes `build/<name>.s10` (or the backend's own
`sourceExtension()`) as a side effect of compiling with `--dump-asm`, before the collision check
a few lines later (`"--out=" + outPath + " is the file --dump-asm writes"`) runs and returns 1.
rcc does refuse with the right message and exit code, but the dump file it already wrote during
compilation is never removed on that refusal path, so `--target=pdp10 --format=raw --dump-asm
--out=build/prog.s10` leaves `build/prog.s10` behind despite the error - the test's
`assertFalse((work / "build/prog.s10").exists())` fails even though the two assertions before it
(nonzero exit, the right stderr text) pass. Needs the collision check to delete the file it just
wrote (or move the check before `compileOneFile()` actually writes it) before returning 1.

## `68010-sun2`'s load address, stack top, and romvec calling convention are unverified guesses

Three numbers/assumptions in
`src/codegen/m68k/M68kAssembler.h` and `src/rt/sun2/sun2.c` are this project's own best guess,
not a confirmed fact from the Sun-2 Architecture Manual, the Firmware Design Document, or the
PROM User's Manual (see this file's own Sun-2 emulator entry above) or from real hardware:

- `kSun2BaseAddress` (`$2000`): where a `--format=raw` image is linked to load. The documents
  read say address 0 upward is the PROM monitor's own `sunromvec` table and workspace and must
  never be touched, but none of them gives a minimum safe offset above that for a loaded
  program - `$2000` just leaves what seemed like generous headroom.
- `kSun2StackTop` (`$100000`): the stack pointer the Sun2 entry sequence sets before `jsr
  fn_main`. The Architecture Manual only says Multibus main memory is "1..4 MBytes"; `$100000`
  (1MB) was picked to match the existing `kInitialSP` convention other 68k targets in this
  project already use, not derived from anything Sun-2-specific.
- The calling convention `src/rt/sun2/sun2.c`'s functions assume for `sunromvec`'s own callable
  routines (`v_getchar`/`v_putchar`/`v_mayget`/`v_mayput`, and now `v_fwritechar`/`v_fwritestr`
  too): one argument pushed on the stack before the call, result in D0, caller cleans up the
  stack after return. The Firmware Design Document shows these being called as ordinary C
  functions (`(*romp->v_putchar)(c)`) but never states the actual ABI; this is this library's
  own guess at a conventional 68k C convention of that era, consistent with this project's own
  M68kCodegen ABI, but not checked against the real monitor.
- Which `sunromvec` fields need one dereference versus two (`sun2_fb_addr()`'s `v_fbaddr` field
  reads once; `sun2_fb_present()`/`sun2_cursor_x()`/`sun2_cursor_y()`'s `v_fbthere`/`v_screen_x`/
  `v_screen_y` fields read twice) is reasoned, not confirmed: it rests on a pattern inferred from
  how two different kinds of field comments read in the Firmware Design Document ("Address of X"
  versus a description of a value or flag itself), cross-checked against one explicit sentence
  for a different field (`v_memorysize`'s value "will be stored in *romp->v_memorysize", not in
  v_memorysize itself) - not against a real `sunromvec.h`, hardware, or an emulator. If the
  pattern is wrong for `v_fbaddr`/`v_fbthere`/`v_screen_x`/`v_screen_y` specifically,
  `sun2_fb_addr()` would return a small integer (a field offset or struct address) instead of a
  real memory address, and every pixel/framebuffer-clear call built on it would write to
  whatever that garbage address happens to be.

None of this can be checked without a working Sun-2 emulator or real hardware - see this file's
own "No verified Sun-2 emulator" entry above, which blocks it. Revisit all of it once one exists:
wrong load address or stack top would show up as corruption of the monitor's own workspace or a
crash on entry; a wrong romvec calling convention would show up as the console/framebuffer
functions hanging, corrupting the stack, or returning garbage; a wrong dereference count would
show up as `sun2_fb_addr()` returning a nonsense address and every pixel operation built on it
corrupting unrelated memory instead of drawing anything.

## No verified NS32000 emulator is wired into the `ns32k` tests

Affects the whole `ns32k` target (`src/codegen/ns32k/`, `src/linker/factory/NS32kLinkerFactory.cpp`)
and every check of it: `tests/run_tests.sh --target=ns32k`, `tests/run_link_tests.sh
--target=ns32k`, `tests/run_ns32k_asm_tests.sh` and `examples/ns32k-freestanding/`'s `make test`.
Neither qemu nor open-simh models the Series 32000, and no pip-installable NS32000 core exists, so
these only compile, assemble and link: they never execute a program or check a test's
`// EXPECT: N` value. What is checked without execution: `tests/isa/ns32k.txt`'s encodings
(generated from the GNU binutils NS32000 opcode table and the databook, independently of
`NS32kAssembler.cpp`), the `asm { }` blocks' bytes, and every relocation in linked objects
(`tests/ns32k_link_test.py`). A development-only instruction-level interpreter (not checked in,
modeled on MAME's NS32000 decoder and covering the instructions the codegen emits) runs the
shared `tests/*.c` corpus, `tests/ns32k/*.c`, `tests/link/` and `ctests/`, with and without
`--optimize`, to the expected results, but it is no independent verification. MAME emulates
NS32000-based machines but isn't a headless CPU runner this project can drive. Remove this entry
once a verified emulator is wired into `check_ns32k()`.

## A constant comparison of `unsigned long long` values of 2^63 or more folds as signed

Affects every target: the frontend's constant folding compares two `unsigned long long`
constants as signed 64-bit values, so `9223372036854775808ULL > 1ULL` and
`18446744073709551615ULL > 1ULL` both fold to 0 (confirmed with `--target=vax-KA780`, which
emits `clrl r0` for the condition, and `--target=ns32k`). The same comparison on variables holding
those values is correct, since it reaches the backends' unsigned compare.

## `--optimize` reuses a local array element read from before a loop that rewrites the array

Affects every target. In
`int a[6] = {6,5,4,3,2,1}; int *q = &a; if (q[2] != 4 || a[5] != 1) return 7; for (i = 0; i < 6; i++) a[i] = a[i] * 10; return a[0] + a[5];`
the optimizer keeps the `a[5]` loaded before the loop in a frame slot and returns `a[0]` plus that
stale value: 61 instead of 70, confirmed on `--target=vax-KA780` under open-simh's `vax780`.
Without `--optimize` the result is 70.

## `vax-KA780` stores a `long long` Local's high word above the Local's frame slot

`VaxCodegen::slotMemAt()` addresses a wide scalar Local's low word at
`fp - localOffsetDescendingWide()` and its high word 4 bytes above it, but the slot spans the 8
bytes ending 4 bytes above the low word's address (`ir::localLowOffset()`'s range). For the Local
at frameOffset 4 the high word lands on `0(fp)`, the VAX call frame's condition-handler longword
(seen in `--optimize` output for `tests/convert_int_to_longlong.c`: `movq r0,-4(fp)`). No test
fails, since no rcc program raises a VAX exception, but a nonzero handler there would be
dispatched to if one did.

## No verified MSP430/MSP430X simulator - `msp430x` execution is unchecked

No pip-/brew-installable or otherwise verified MSP430/MSP430X simulator or emulator (mspsim, qemu,
a vendor tool) was found for this project. `tests/run_tests.sh --target=msp430x` and
`examples/msp430x-freestanding`'s own `test` target therefore only compile (and, for the example,
link); nothing on this target has ever actually been executed and checked against an expected
result. `tests/msp430x_assembler_test.cpp` checks the assembler's own encoded bytes directly (no
execution needed there), but the codegen's run-time correctness - calling convention, the
software `msp430x_mul16`/`msp430x_udiv16`/`msp430x_sdiv16` helpers, wide-value stack layout,
comparisons - is unverified.

## `msp430x` has no wide (`long`/`long long`) multiply or divide

The MSP430 core has no hardware multiply or divide instruction at all (not even for a plain
16-bit `int` - see the entry just above on why `msp430x_mul16`/`msp430x_udiv16`/`msp430x_sdiv16`
exist), so there is no real hardware or verified reference to build a 32-/64-bit software
multiply/divide routine against, the same scope cut this project's own `pdp11`/`pdp10`/`z8000`/
`cp1610` backends already make. `Msp430xCodegen.cpp`'s `genWideMul()`/`genWideDivMod()` reject
`*`/`/`/`%` on a `long`/`long long` operand with a compile error; `tests/run_tests.sh` excludes
`types_longlong_divmod.c`/`types_longlong_divmod_repeated.c` for this target.

## `msp430x`'s 20-bit relocatable addresses only patch their low 16 bits

`MOVA`/`CMPA`/`ADDA`/`SUBA`/`CALLA`/an X-suffixed `.A` instruction's 20-bit immediate or absolute
operand packs that value's bits 19:16 directly into its own opcode word at assembly time (see
`Msp430xAssembler.cpp`'s own `emitMova()`/`emitCalla()`/`emitCmpAddSubA()`), with only the low 16
bits going into a separately relocatable extra word (`kMsp430xRelocAbs16`). A label or external
symbol whose final linked address needs bit 16 or above set would have that high nibble silently
stay whatever it was at assembly time (usually 0) instead of being patched. This never actually
happens on this backend today - every object links into a flat image based at `$1000` and well
under 64KB (`kMsp430xBaseAddress`), so every real address here fits in 16 bits - but a genuinely
20-bit relocatable target isn't supported.

## No verified ESP8266/Xtensa-LX106 emulator - `esp8266` execution is unchecked

QEMU's own `xtensa` target (`qemu-system-xtensa -machine help`) only ships the `dc232b`/`de212`
machine configs, both windowed-register cores; the ESP8266's own Xtensa LX106 core
(`XCHAL_CORE_ID "lx106"`, non-windowed, call0 ABI) is a different configuration QEMU doesn't
build. No other emulator (simulator package, vendor tool) was found either. `tests/run_tests.sh
--target=esp8266` and `examples/esp8266`'s own `test` target therefore only compile (and, for
the example, link); nothing on this target has ever actually been executed against an expected
result. `tests/esp8266_assembler_test.cpp` checks the assembler's own encoded bytes directly (no
execution needed there); the codegen's run-time correctness was instead checked with a
throwaway, non-shipped interpreter covering the instruction subset the codegen emits, run
against the shared `tests/*.c` corpus's own "// EXPECT: N" values - not a substitute for a real
verified emulator, and not part of this project's own test suite.

## Several optional Xtensa configuration items are unconfirmed for the lx106 core

`Esp8266Assembler.cpp`/`docs/platforms.md` confirm the lx106 core's option set (Windowed/Loop/
Boolean/MAC16/DIV32 all absent; Density/MUL16/MUL32/L32R/NSA/CCOUNT present) from the real
`core-isa.h`/`xtensa-config.h`/`xtensa-modules.c` Espressif ships for this exact core. Two things
in that same source material are still unconfirmed and are not implemented or guessed at:
LITBASE's reset value (so `l32r` is assumed PC-relative, never absolute-literal-pool mode), and
the special-register numbers for `IBREAKA0`/`DBREAKA0`/`DBREAKC0` (present in the opcode table,
their SR numbers weren't extracted) - `rsr`/`wsr`/`xsr` on those three names isn't available;
the raw SR number still is. Three Espressif-specific opcodes the same table lists (`rer`, `wer`,
`wsr.176`) aren't documented anywhere else and aren't implemented either.

## `esp8266`'s linked (`--link`) entry sequence doesn't copy a global's nonzero initializer into DRAM

Esp8266LinkerFactory.cpp's synthesized entry zeroes all of DRAM and calls `fn_main`, but (unlike
the single-file, non-`--link` compile path, which emits a `fn___rcc_init_<first global>` routine
and calls it from its own `_start`) nothing in the linked entry sequence invokes any linked
object's own init routine. A separately-compiled (`--format=coff` + `--link`) esp8266 program
with an initialized global therefore starts with that global still zeroed, not initialized;
every global the single-file compile path produces (`tests/run_tests.sh --target=esp8266`,
`examples/esp8266`) is unaffected, since that path always calls its own init routine directly.

## `esp8266img`'s flash mode/size/frequency byte is a fixed, unverified default

`Esp8266ImageFormatWriter` always writes QIO/4Mbit/40MHz (byte value 0x00) rather than probing or
taking a real board's actual SPI flash configuration - a reasonable common default (matching
many ESP8266 modules), but never checked against real hardware or a real `esptool.py`-written
image's own byte for byte comparison beyond the publicly documented field layout.

## `esp8266`'s GPIO runtime doesn't reconfigure IO_MUX pad function

`src/rt/esp8266/esp8266.h`'s `esp8266_gpio_*()` functions only touch the GPIO controller's own
registers (`ESP8266_GPIO_ENABLE*`/`ESP8266_GPIO_OUT*`/`ESP8266_GPIO_IN`), never the separate
`PERIPHS_IO_MUX` pad-function-select registers a pin needs reprogrammed away from its own
non-GPIO default function (UART, SPI flash, …) before GPIO control actually reaches the physical
pin. GPIO0 and GPIO2 default to the GPIO function already and work with no IO_MUX write; every
other pin needs one this runtime doesn't make, since the per-pin IO_MUX register offsets are
less consistently documented across modules than the GPIO/UART register maps this runtime relies
on elsewhere.

## `esp8266` has no `tests/run_link_tests.sh`/dedicated Python link test

Separate compilation (`--format=coff`/`elf`/`aout` then `--link`) works - `Esp8266LinkerFactory.cpp`
merges objects, patches `call0`/flash/RAM relocations, and the ESP8266-specific exercise in
`examples/esp8266` and manual testing both link correctly - but, unlike `ns32k`/`vax-KA780`/
`avr`/`alpha`/etc., `esp8266` was never added to `tests/run_link_tests.sh`'s own per-target
dispatch, and there's no `tests/esp8266_link_test.py` checking multi-object linking (cross-object
calls, globals, recursion, long long arguments) byte-exact or end to end the way those targets'
own link tests do.

## `--dump-asm` drops the org/entry header for most backends, unlike `pdp7`/`avr`

`Backend::perFileAsm()`'s documented contract (`src/codegen/Codegen.h`) is that text with no
single owning Slot/Function - the `org`/base-address line, any fixed-register equates, and the
whole-program entry/halt sequence - is attributed to whichever file defines `main`, so a
single-file `--dump-asm` always gets a complete, reassemblable `.s`. `Pdp7Codegen.cpp` and
`AVRCodegen.cpp` implement this (a `homeFile` computed from `mainFn`, with the header's own code
range pushed onto `codeRanges` under it); confirmed by inspection, every other `Codegen.cpp`
checked - `Z80Codegen.cpp`, `W65816Codegen.cpp`, `STM8Codegen.cpp`, `I8080Codegen.cpp`,
`M65C02Codegen.cpp`, `SM83Codegen.cpp`, `I8008Codegen.cpp`, `MC68328Codegen.cpp`,
`Pdp10Codegen.cpp`, `PIC18Codegen.cpp`, `Tms320C6713Codegen.cpp` (not an exhaustive list - most
backends were never checked) - writes this header straight into `code_`/`trailer_` before any
`codeRanges` entry exists, so it never lands in any file's own `perFileAsm()` text and
`--dump-asm` silently drops it. The dumped `.s` still looks plausible (it starts at `fn_main:`)
but isn't a complete program: reassembling it with `--format=asm`/`--format=raw` either fails to
resolve the fixed-register names at all, or (worse, for a backend whose assembler falls back to
auto-numbering an undeclared name) assembles without error into a binary with the wrong addresses
for every one of those registers - confirmed by comparing a dump-then-reassemble object against
a direct compile's object byte for byte. Affects `--dump-asm` on every backend above;
`--target=6502`/`pdp7`/`avr` are unaffected: `M6502Codegen.cpp` implements the same `homeFile`/
header-codeRanges pattern as `Pdp7Codegen.cpp`/`AVRCodegen.cpp`.

## `--format=trs80m1boot`/`trs80m3boot`'s floppy-controller protocol is unverified against real hardware or timing

`src/bootloader/trs80/Trs80BootSector.cpp` generates self-booting TRS-80 Model I/III
disk images, with no TRSDOS/LDOS/NEWDOS (see `docs/platforms.md`'s own `trs80m1boot`/`trs80m3boot`
entry). Unlike `--format=a2boot` (whose core 6-and-2 GCR algorithm is solid, with one specific,
narrow, named gap - see that entry above), nothing here has been checked at all: there is no
TRS-80 emulator anywhere in this project, not even one modeling the floppy disk controller the
way `tests/apple2_sim.py` at least tries to for the Disk II controller, so this boot sector has
never run against real or emulated hardware in any form. The register addresses, command bytes,
and command sequence were reconstructed from two real DOS boot-sector disassemblies (a Model I
and a Model III NEWDOS/80 v2.0 BOOT/SYS, both fetched and read in full) rather than a WD179x-
family datasheet or a running machine, and even that reconstruction deliberately diverges from
what those two real boot sectors do in three ways: this generator polls the DRQ status bit
before every single byte on both models (the real Model III boot sector instead uses an NMI-
driven, unpolled `ini` block-transfer loop for speed - abandoned here as a second, separately
unverified timing assumption on top of everything else); it selects single density on a Model III
(the real disassembled boot sector used double density, which a Model I's WD1771 can't read at
all, so single density was chosen to keep one geometry working across both models) without
re-deriving whether the real WD1793's single-density Read Sector timing matches what a Model I's
WD1771 expects; and it always issues Restore (seek to track 0) in place of Seek, since this format
never reads any other track - correct in spirit (Restore seeks to track 0 and clears the track
register as a side effect) but not something either real boot sector's own code path exercises,
since both of them do step across tracks. Affects every program linked with `--format=trs80m1boot`
or `trs80m3boot`; not fixed, and not fixable without a TRS-80 Model I or Model III (hardware or an
accurately-timed emulator) to actually boot this against.

## A cast whose operand is a non-struct `.`/`->` member access is rejected

`(int *)b.data` (where `b.data` is itself a plain pointer/scalar member, not a struct-by-value
one) fails with `'.' requires an addressable struct value (a variable, array element, pointer
dereference, or another member)` even though `b.data` alone, with no cast around it, compiles
and reads correctly. `BuildAst.cpp`'s `CastExprContext` branch builds its operand through the
same path a struct-by-value `.`/`->` read uses, which only accepts the shapes
`addressableStructValue()` recognizes (a plain variable/array element, a pointer dereference, or
another member) - a `MemberAccess` whose own value is a scalar or pointer isn't one of those,
so the cast rejects it instead of falling back to the ordinary (non-addressable) member-read
path `ip = b.data;` already takes. Affects every target; worked around in
`tests/void_pointer_struct_member.c` by reading the member into a plain local first and casting
that instead of the member access directly.

## ANTLR-generated `*Sempred()` functions warn `-Wunused-parameter` on `_localctx`

Every generated parser's `<Rule>Sempred(<Rule>Context *_localctx, size_t predicateIndex)` (e.g.
`BasicParser::exprSempred`, `CParser::condExprSempred`) reads the shared `_ctx` member instead of
its own `_localctx` parameter, so `-Wall -Wextra` (this Makefile's own `CXXFLAGS`) warns
`unused parameter '_localctx'` on every one of them - confirmed on `CParser.cpp`/`BasicParser.cpp`.
Pre-existing in the checked-in `src/generated/` output of ANTLR 4.13.2's own C++ target template
(byte-identical before and after any of this session's own `grammar/c/CParser.g4` edits - `git
diff` shows no change to either function), just never seen because `src/generated/*.cpp.o` are
normally already up to date and never recompiled from scratch; it resurfaces on any `make`
following `scripts/generate-grammars.sh` (which rewrites every file in `src/generated/`,
regardless of which single `.g4` actually changed), on every grammar, not just `c`'s. Not fixable
here without either patching ANTLR's own template or suppressing the warning specifically for
`src/generated/` in this Makefile - a call the project should make deliberately, not as a side
effect of an unrelated grammar change.

## A call through a computed function address always returns a plain `int`, even when the real callee returns something wider

`ExprKind::CallPtr`'s own result type is hardcoded to plain `int` (`IRBuilder.cpp`'s own
`out->type = Type{BaseType::Int, false};`) since the real callee isn't known at compile time, so
there's no declared return type to use instead. On a target where `int` is narrower than the
real callee's actual return type (e.g. `--target=6502`, where `int` is 2 bytes but `long` is 4),
calling a `long`-returning function through a computed address silently reads/sign-extends only
the narrow portion a plain `int` result would occupy, discarding the rest - confirmed with zero
arguments (`long (*fp)(void); fp = &f; return (fp)();`), so this predates (and is unrelated to)
`CallPtr` gaining real-argument support. It doesn't reproduce on a target where `int` and `long`
share the same width (e.g. `--target=i386`, where both are 4 bytes) - the narrow and real results
happen to coincide there, which is why it went unnoticed until a value too large to fit `int`
surfaced it on 6502. Affects every target whose own `int` is narrower than some wider type a
function pointer might point to; not fixed, since fixing it for real needs a declared callee
signature this subset's computed calls don't have access to by design.

## No verified Z180/HD64180 simulator/emulator is wired into `tests/run_tests.sh`

Affects `tests/run_tests.sh`'s `check_z180()`. `z80-python` (the Z80 core `check_z80()` runs
`--target=z80` programs on) has no Z180 mode: it doesn't decode any of the Z180's own 13
mnemonics (`IN0`/`OUT0`/`TST`/`TSTIO`/`SLP`/`MLT`/`OTIM`/`OTIMR`/`OTDM`/`OTDMR`), and nothing in it
distinguishes Z180 timing or behavior from the Z80's even for the instructions the two share. No
other pip-installable Python Z180/HD64180 core, qemu target, or other emulator was found for this
project, so `check_z180()` only compiles+assembles every `tests/*.c` file and reports a compile
result - it never executes the output or checks a test's own `// EXPECT: N` value. `--target=z180`
program correctness (beyond "the compiler and assembler accept it") is unverified by this
project's own test suite; `tests/z180_assembler_test.cpp` still checks every encoded instruction's
exact bytes, since that doesn't need execution.
