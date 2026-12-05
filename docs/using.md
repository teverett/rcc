# Command-line switches

A build produces a single `rcc` binary (`build/bin/rcc`) that runs in
one of two modes:

- **Compile mode** (the default): turns one or more source files into
  target assembly and, unless asked for raw assembly text, assembles
  that into a real binary format. The source language is chosen per
  file by its extension (`makeFrontend()` in `src/main.cpp`): `.c` is
  the C subset described in [`docs/language.md`](language.md), `.bas`
  is the BASIC dialect in [`docs/basic-language.md`](basic-language.md),
  `.pas` is the Pascal subset in
  [`docs/pascal-language.md`](pascal-language.md), and `.k` is K, a
  small C-family, object-oriented language with generics, described in
  [`docs/k-language.md`](k-language.md). Every frontend
  lowers to the same `rcc::AST`/IR, so everything past AST-building -
  optimization, codegen, linking - is shared and language-independent.
  A `.s` file skips all of that: it's read as-is and handed straight to
  the selected `--target`'s in-process assembler, on the understanding
  that its text is already valid rccasm (see [`docs/asm.md`](asm.md))
  for that target - the same grammar a `.c` file's own `asm { }` blocks
  use and `--dump-asm` saves (`compileOneFile()` in `src/main.cpp`).
- **Link mode** (`--link`): combines separately-compiled `.o` files
  (COFF/ELF/Mach-O/a.out objects produced by `--format=coff`/`elf`/
  `macho`/`aout`) into one linked image.

See [`docs/platforms.md`](platforms.md) for the full list of targets
and what each one's own hardware/instruction set actually is.

## Compile mode

```
rcc [--target=<name>] [--format=asm|<target-specific>] [--out=file]
    [-I<dir> ...] [--optimize] [--dump-ir] [--dump-asm] [--debug-map] [--verbose]
    file.c|file.bas|file.pas|file.k|file.s [file2.c|file2.bas|file2.pas|file2.k|file2.s ...]
```

| Switch | Meaning |
| --- | --- |
| `--target=<name>[-<host>]` | Which backend to compile for, and optionally which real OS the produced executable will run on. `<name>` default: `pdp7`. One of `pdp1`, `pdp7`, `8086`, `8088`, `8086-dos`, `i286`, `i286-dos`, `6502`, `65c02`, `w65816`, `atari2600`, `2a03`, `68000`, `68010`, `68010-sun2`, `68000-amiga`, `mc68328`, `msp430x`, `pdp11`, `z8000`, `cp1610`, `cp1610-intv`, `pdp10`, `stm8`, `m16c`, `m30626fjpfp`, `m32c`, `r32c`, `8080`, `z80`, `z80-coleco`, `z80-gamegear`, `z80-sms`, `z80-msx`, `z80-msx2`, `z80-kaypro`, `z80-sordm5`, `z80-mtx`, `z80-lynx`, `z80-einstein`, `z80-zx81`, `z180`, `sm83-gameboy`, `6809`, `6809-vectrex`, `tms9900`, `8008`, `8051`, `8052`, `8031`, `8032`, `stm32`, `i386`, `i386-pcbios`, `i486`, `i586`, `pic16`, `pic18`, `r10000`, `r4000`, `riscv32`, `riscv64`, `cortex-m3`, `cortex-m4`, `cortex-m7`, `cortex-m33`, `armv7a`, `armv8a`, `powerpc`, `sparc`, `vax-KA780`, `vax750`, `vax730`, `vax725`, `vax782`, `vax784`, `vax785`, `vax8600`, `vax8650`, `vax8200`, `vax8250`, `vax8300`, `vax8350`, `vax8800`, `vax8820`, `vax8830`, `vax8840`, `microvax1`, `microvax2`, `microvax3300`, `microvax3400`, `microvax3500`, `microvax3600`, `microvax3800`, `microvax3900`, `vaxstation2000`, `vaxstation3100`, `vaxstation4000`, `vax4000`, `vax6000`, `vax7000`, `vax9000`, `rtvax300`, `ns32k`, `avr`, `alpha`, `saturn`, `tms320c6713`, `vex`, `moarvm`, `esp8266` — see `docs/platforms.md`. Several of these are deliberate, software-identical aliases for a sibling target rather than separate backends (`8088`→`8086`, `8052`/`8031`/`8032`→`8051`, `r4000`→`r10000`, `cortex-m4`/`cortex-m7`→`cortex-m3`, `m30626fjpfp`→`m16c`, every other `vax*`/`microvax*`/`vaxstation*`/`rtvax300` name→`vax-KA780`, see `isVaxTarget()` in `src/main.cpp`) - see each one's own entry in `docs/platforms.md` and `src/main.cpp`'s own `makeBackend()` comment. `<host>` defaults to `none` (freestanding/bare metal) and is otherwise `linux`/`windows` (`i386` only) or `macos` (`armv8a` only) - see "Hosted executables" below. Run `rcc --list-platforms` for every `<name>-<host>` combination actually supported. |
| `--list-platforms` | Prints every `<name>-<host>` triple and every `--platform=<name>` name this build actually accepts, one per line, and exits - generated directly from `kTargetNames`/`hostsFor()`/each target's own `TargetLinker::outputFormats()` or `Backend::assembledFormats()` (`src/main.cpp`'s `allPlatforms()`), so it can never list a name `--target`/`--platform`/`--link` would then reject. This is the live, authoritative answer to "what can I pass to this build" - prefer it over any prose enumeration below, which can go stale. |
| `--format=<fmt>` | What to produce. `asm` (the default) means "just the generated assembly text, don't assemble it". Every target supports the same uniform set of real formats, each handed to that target's own in-process assembler - no external assembler tool needed for any of them: `raw` (a complete, directly-loadable whole program, loaded/entered at that target's own fixed base address, with no boot-sector/BIOS/OS loading convention of any kind - building a bootable image from it, if ever wanted, is not this compiler's job; `hex` instead, for `pic16`/`pic18`'s own Intel-HEX convention), and the five real object-file formats real separate compilation uses - `coff`, `elf`, `macho`, `aout` (each a genuine relocatable object with symbols/relocations, for a future `--link` step), and `objraw` (a bare, symbol-less dump of the assembled bytes, for inspection only - it can never be `--link`ed, since it has thrown away the very `fn_main` symbol every target's linker needs). The two oldest targets keep their own historical format names instead: `pdp7` supports `a7out`, `list`, `ptr`, `rim`, `coff` (word-oriented paper-tape/listing formats, from before the format-neutral object model existed); `8086`/`8088`/`8086-dos`/`i286`/`i286-dos` support `raw`, `coff`, `elf`; `vex` supports `raw`, `coff` (a genuine relocatable object, unlike the next two). Two targets support fewer formats than the uniform set, with no real object format at all: `saturn` supports only `raw`/`coff` (its own `--link` output is also called `raw`, same name used for the single-file compile format - see `docs/platforms.md`); `tms320c6713` supports only `raw` (it has no relocatable object format and so no `--link` support at all). `pdp1` also has no real object format and so no `--link` support at all: it supports only `list` (a debug listing) and `rim` (a bootable paper tape, its own loader protocol - not pdp7's `rim`). A non-object format (`raw`/`hex`/`bin`/`asm`, `pdp7`'s own `a7out`/`list`/`ptr`/`rim`, or `pdp1`'s own `list`/`rim`) takes exactly one `.c`/`.bas`/`.pas`/`.k`/`.s` file - only the real object formats support combining multiple independently-compiled files, via `--link` afterward. |
| `--out=file` | Where to write the result. Omit it to write to stdout; with an object format and no `--out`, output instead goes to `build/<name>.o` (one per input file). |
| `-I<dir>` | Adds a directory the C frontend's preprocessor searches for a `#include`, in the order given. An `#include "..."` tries the including file's own directory first, then each `-I<dir>` in order, then falls back to the as-given (cwd-relative) path; `#include <...>` skips straight to the `-I<dir>` list, then that same fallback. Repeatable; ignored by the `.bas`/`.pas`/`.k` frontends (and by a `.s` input, which has no preprocessor pass at all). Takes effect only in compile mode - combining it with `--link` is rejected. |
| `-D<name>` or `-D<name>=<value>` | Predefines a preprocessor macro, as if `#define <name> <value>` were the first line of every input file - `<value>` defaults to `1` when `=<value>` is omitted. Repeatable. Applied after every `--target`'s own built-in macro (`__PDP7__` and so on - see `src/main.cpp`'s own `predefinedMacros` block), so a `-D` can override one of those too. Same restrictions as `-I`: ignored by the `.bas`/`.pas`/`.k` frontends and by a `.s` input, and takes effect only in compile mode - combining it with `--link` is rejected. |
| `--optimize` | Run every registered IR optimizer (see `docs/optimization.md`) before codegen. Off by default. |
| `--dump-ir` | Also write each input file's intermediate representation to `build/<name>.ir`, for inspection (see `docs/ir.md`). Rejected for a `.s` input, which has no IR to dump - it's already assembly text. |
| `--dump-asm` | Also write each input file's generated assembly to `build/<name><ext>`, where `<ext>` is this target's own extension - `.s` (pdp1, pdp7, saturn, and vex - all four share this extension), `.asm` (8086/8088/8086-dos/i286/i286-dos), `.s65` (6502/atari2600/2a03 - all three share this extension), `.s65c` (65c02), `.s816` (w65816), `.s6809` (6809), `.s99` (tms9900), `.s68`/`.s328` (68000/68010/68010-sun2/68000-amiga, all four sharing this extension, and mc68328), `.s430x` (msp430x), `.s11` (pdp11), `.s8k` (z8000), `.s16` (cp1610), `.s10` (pdp10), `.s8m` (stm8), `.s16c` (m16c and m30626fjpfp - both share this extension), `.s32c` (m32c), `.sr32c` (r32c), `.s80`/`.sz80`/`.s08` (8080/z80 (also used by z80-coleco, z80-gamegear, z80-sms, z80-sordm5, z80-mtx and z80-lynx)/8008), `.sz180` (z180), `.ssm83` (sm83-gameboy), `.s51` (8051/8052/8031/8032), `.pic16`/`.pic18` (pic16/pic18), `.s32` (stm32), `.s386` (i386/i386-pcbios/i486/i586 - all four share this extension), `.sarm` (armv7a and cortex-m3/m4/m7 - both ARM backends share this extension), `.s64` (armv8a), `.smips` (r10000/r4000), `.sriscv32` (riscv32), `.sriscv64` (riscv64), `.sppc` (powerpc), `.ssparc` (sparc), `.svax` (vax-KA780 and all 32 of its model-number aliases - every VAX name shares this extension), `.s32k` (ns32k), `.savr` (avr), `.salpha` (alpha), `.stms6713` (tms320c6713),
`.moarvm.lst` (moarvm - a human-readable per-frame op listing, not the real bytecode, since this
target has no textual assembly form at all; see `docs/platforms.md`). An `--out` naming that same
file (or `--dump-ir`'s `build/<name>.ir`) is refused. |
| `--debug-map` | Also write a lightweight FILE/SYM/LINE debug map to `build/<name>.dbgmap` (see `docs/debug-map.md` for the full list of 39 supported targets - everything except `parrotvm`/`moarvm`). Works for a whole-program-final format (`rim`/`raw`/`hex`) directly, and also under real separate compilation (`--format=coff` + `--link`): a compile step writes a pre-link sidecar (`<obj>.dbgpre`) that a later `--link` with `--debug-map` reads back and resolves to final addresses - see `docs/debug-map.md`'s own section on this. Not supported for a hosted target's `--link` (goes through a different linker). |
| `--verbose` | Prints each IR-to-IR optimizer's own before/after effect (only meaningful together with `--optimize`) and other internal diagnostic detail as the compile runs, to stderr. Off by default. |
| `-h`, `--help` | Print usage and exit. |

Real separate compilation is the only way to combine more than one
`.c` file into a final program: compile each file on its own with
`--format=coff` (or `elf`/`macho`/`aout` - one invocation, several
files, each compiled completely independently, one `build/<name>.o`
per file), then combine every `.o` with `--link` into the final
program.

### Hosted executables

For an i386 Linux executable, compile with the `i386-linux` triple so
external symbols and calls use the i386 C ABI (`--format` is then implied
as `elf`):

```sh
rcc --target=i386-linux --out=main.o main.c
rcc --link --target=i386-linux --out=app \
    main.o -L/usr/lib/i386-linux-gnu -lm -lc
```

Hosted links use rcc's internal i386 ELF writer and never invoke an
external linker. It supports static executable images, ordinary static
archives and i386 ELF shared libraries. Shared-library imports use ELF dynamic symbols and
PLT/GOT relocations; dynamic executables name `/lib/ld-linux.so.2` as
their interpreter. `-lc` links the real target libc and selects
`__libc_start_main` startup so libc initialization and termination run
normally, including buffered output flushing. Libc-free executables call
`main` directly and exit through the Linux i386 syscall ABI.
`-L<dir>` adds a library search directory and `-l<name>` prefers
`lib<name>.so`, then falls back to `lib<name>.a`. `-l:<filename>` selects
an exact filename, including versioned shared-library filenames such as
`libfoo.so.1`; positional `.so` and archive paths are also accepted.
Bounded GNU `INPUT`, `GROUP`, `AS_NEEDED`, and `OUTPUT_FORMAT` scripts and
versioned dynamic function imports are supported. See
[`hosted-linux.md`](hosted-linux.md) for input formats and limits.
Unresolved imports are rejected. `--linker=<path>` is unsupported and fails rather than falling
back. Omitting `--out` writes
`a.out`.

For 32-bit Windows PE executables and COFF `.lib` libraries, use the
`i386-windows` triple when compiling and linking (`--format` is then
implied as `coff`):

```sh
rcc --target=i386-windows --out=main.obj main.c
rcc --link --target=i386-windows --out=app.exe \
    main.obj -Lpath/to/libs -lfoo
```

Hosted links use rcc's internal PE32 writer. Ordinary static COFF
archives (`.lib` or `.a`) are selected lazily. Microsoft short import
objects and GNU import archives (`.dll.a`) supply named or ordinal DLL
imports, including `__imp_` data pointers. A positional i386 DLL or
`-l<name>` can also resolve exports directly from a real DLL.
`-L<dir>` adds a search directory; library lookup tries `<name>.dll`,
`<name>.lib`, `lib<name>.dll.a`, and `lib<name>.a`. On Windows, the
system's `SysWOW64` and `System32` directories supply target runtime DLLs.
Use `-lmsvcrt` for C runtime functions such as `puts`; termination then
calls the CRT's `exit`, flushing buffered output. Libc-free programs
terminate through `kernel32.dll`'s `ExitProcess`.

PE output contains loader import metadata and HIGHLOW base relocations
for absolute pointers, enabling rebasing and ASLR. Initialized data and
BSS from ordinary COFF sections are supported. The current object model
combines code and writable data in a read/write/execute image section;
the relocation section is read-only. Startup calls `main` with
`argc == 0` and `argv == NULL`. TLS, static constructors, COMDAT, weak
externals, linker directives, and general MSVC linker-option compatibility
are not supported and produce explicit errors. This mode supports i386
only. `--linker=<path>`
and `--windows-linker=<kind>` are rejected; there is no external fallback.

For Apple Silicon macOS arm64 executables, use the `armv8a-macos` triple
(`--format` is then implied as `macho`):

```sh
rcc --target=armv8a-macos --out=main.o main.c
rcc --link --target=armv8a-macos --out=app \
    main.o -lSystem
```

This mode emits 64-bit arm64 Mach-O objects and internally links
executable images with dyld import/binding metadata and an ad-hoc code signature.
`-lSystem` resolves real system functions such as `puts` through the SDK's
text-based stubs; the resulting executable uses libc's `exit` for termination.
Custom arm64 dylibs and ordinary static archives are supported, including
transitive archive dependencies, imported functions, initialized data, and BSS.
Objects accept `__text`, writable `__data`, and zero-fill `__bss`; other
nonempty sections, TLS, constructor processing, relocations stored in initialized
data, and weak/coalesced-definition selection are unsupported.
Library lookup accepts `-L<dir>`, `-l<name>`, and explicit dylib/archive paths.
Startup calls `main` without command-line arguments. Libc-free programs
use direct syscall termination. Unsupported relocations, linker scripts,
and unresolved symbols fail explicitly.
`--linker=<path>` is unsupported; hosted macOS mode targets Apple Silicon
only.

The `examples/hosted-hello/` directory contains `hello.c` and a Makefile with native
`macos`, `linux`, and `windows` build targets. `make -C examples/hosted-hello` builds
the target matching the host OS; use `make -C examples/hosted-hello macos`, `linux`,
or `windows` explicitly. Hosted links use rcc's internal linker and do not
require an external system linker.

## Link mode

```
rcc --link [--target=<name>[-<host>]] --format=<target-native> [--gc-sections] [--base=<word-addr>] [--out=file] file1.o [file2.o ...]
```

| Switch | Meaning |
| --- | --- |
| `--link` | Switches from compile mode to link mode. |
| `--target=<name>[-<host>]` | Which target's linker to use. Default: `pdp7`. Every target listed above except `pdp1` and `tms320c6713` supports `--link` (see the `--format` row below for why those two don't); none of the others is limited to single-file whole-program compiles. A hosted triple (`i386-linux`, `i386-windows`, `armv8a-macos`) links internally instead - see "Hosted executables" above; `--format` is then implied and `--gc-sections` doesn't apply. |
| `--platform=<name>` | Sugar over `--target`/`--format` together, as one name (e.g. `6502-dos33`, `z80-coleco-colecorom`) instead of two flags - see `--list-platforms` above for every name it accepts. Resolves to the same `--target`/`--format` pair the equivalent two-flag invocation would use; can't be combined with an explicit `--target` or `--format`. Its own format component describes the *final*, linked product, which doesn't exist yet in a plain compile step - so without `--link`, the same `--platform=<name>` instead assumes `coff` (the one real relocatable object format), letting a multi-file build reuse one literal `--platform` value for every step of its pipeline, compile and link alike. A target with no `coff` option at all (`pdp1`/`tms320c6713` - see `--list-platforms`) has nothing to assume, so its own named format is used as-is either way. |
| `--format=<fmt>` | Final linked output format (see `--list-platforms` above for the live list of every target's actual choices). Every target except `pdp7`/`saturn`/`tms320c6713`/`vex`/`6502`/`65c02`/`atari2600`/`2a03`/`z80`/`z80-coleco`/`z80-gamegear`/`z80-sms`/`z80-msx`/`z80-msx2`/`sm83-gameboy`/`w65816`/`6809`/`6809-vectrex`/`68000-amiga` supports the same uniform set: `raw` (just the final bytes, no container at all), `coff`, `elf`, `aout`. (`8086`/`8088`/`8086-dos`/`i286`/`i286-dos` link to exactly this same uniform set too - they only diverge from it in compile mode, where their `--format` choices are `raw`/`coff`/`elf` with no `aout`; see the `--format` row above.) `pdp7` supports its own historical set instead - `a7out`, `list`, `ptr`, `rim`, `coff`, `aout`; `saturn` and `vex` support only `raw`, `coff` (no `elf`/`aout`). `8080` supports the uniform set plus `hex`, standard Intel HEX ASCII records (16 data bytes per record, a trailing type-01 EOF record) - the same byte layout the Intellec 8/MOD 80 monitor's own tape `W`/`R` commands punch and read, and the same name/format `pic16`/`pic18` already write for a single compiled file - see `src/fileformat/hex/IntelHexFormat.h`'s own header comment, and `docs/platforms.md`'s own `Intellec 8/MOD 80` entry. `atari2600` supports the uniform set plus `a26`, a bare, headerless Atari 2600 cartridge ROM image (2048 or 4096 bytes, `NMI`/`RESET`/`IRQ` vectors written into its own last 6 bytes) - see `src/fileformat/atari2600/Atari2600RomFormat.h`'s own header comment, and `docs/platforms.md`'s own `atari2600` entry for why this is a separate target from `6502` rather than just another one of its formats. `2a03` supports the uniform set plus `nes`, a real iNES ROM image (16-byte header, then a fixed, non-bankswitched 32768-byte PRG-ROM bank with `NMI`/`RESET`/`IRQ` vectors written into its own last 6 bytes) - see `src/fileformat/nes/NesRomFormat.h`'s own header comment, and `docs/platforms.md`'s own `2a03` entry for why this is a separate target from `6502` rather than just another one of its formats. `6502`/`65c02` support the uniform set plus two Apple ][-specific conventions: `dos33` (DOS 3.3's own real "B" binary-file byte stream - a 4-byte load-address/length header, then the same bytes `raw` writes) and `prodos` (the same bytes `raw` writes, plus a 3-byte `file_type`/`aux_type` footer carrying ProDOS directory metadata rcc's own convention, not a disk image - see `src/fileformat/dos33/Dos33Format.h`'s and `src/fileformat/prodos/ProDosFormat.h`'s own header comments for exactly what's in each and what still needs an external disk-image tool), plus `prg`, the Commodore VIC-20/C64/PET "PRG" byte stream every KERNAL `LOAD`/`SAVE` and emulator (VICE) reads directly - a 2-byte little-endian load address, then the same bytes `raw` writes, with no length field at all (unlike `dos33`) - see `src/fileformat/prg/PrgFormat.h`'s own header comment, plus `atari`, the Atari 400/800 DOS binary-load byte stream - a leading `$FFFF` marker, then one or more start/end-addressed segments (the same bytes `raw` writes as the first segment, plus a second segment this writer appends that pokes the OS's own `RUNAD` vector so the file autoruns) - see `src/fileformat/atari/AtariExeFormat.h`'s own header comment for exactly what's in each segment, plus `ssd`, a real Acorn DFS single-sided disc image - two 256-byte catalogue sectors (track 0, sectors 0-1) naming one file ("CODE", unlocked, in the root directory) with the linked load/execution address and length, then the same bytes `raw` writes starting at sector 2 - 400 sectors (40 tracks) unless the program needs more, in which case the image grows to 800 sectors (80 tracks) instead - see `src/fileformat/dfs/DfsFormat.h`'s own header comment for the exact catalogue byte layout, plus `a2boot`, a self-booting Apple ][ disk image with no DOS 3.3/ProDOS filesystem at all - a full 35-track, 143360-byte image whose track 0, sector 0 is hand-generated 6502 code that replays the Disk II controller's own GCR nibble protocol by hand to load the rest of the program (track 0 only, at most 3840 bytes) off the raw disk and jump to it - see `src/fileformat/apple2boot/Apple2BootDisk.h`'s own header comment for the exact layout and `src/bootloader/apple2/Apple2BootSector.h`'s for the boot code itself, and `docs/known-bugs.md` for this format's unverified GCR decode. `i386-pcbios` supports the uniform set plus `img`, a self-booting PC BIOS floppy disk image with no DOS/filesystem at all - a full 1.44MB, 80-cylinder/2-head/18-sector-per-track image whose first sector is a hand-generated 16-bit boot sector that loads the rest of the program (cylinder 0, head 0 only, at most 8704 bytes) directly off the disk via `INT 13h`, switches to 32-bit protected mode, and jumps to it - see `src/fileformat/pcbiosboot/PcBiosBootDisk.h`'s own header comment for the exact layout and `src/bootloader/i386pcbios/PcBiosBootSector.h`'s for the boot code itself; unlike `a2boot` above, this one has no unverified piece - see `docs/platforms.md`'s own `i386-pcbios` entry, which was hand-verified end to end under `qemu-system-i386`'s own GDB stub booting through real BIOS POST. `z80` supports the uniform set plus `cmd`, TRS-80 DOS's own "/CMD" load-module byte stream - a sequence of TYPE/LENGTH/DATA records (one or more load-address-prefixed code chunks, then a transfer-address record) rather than a single header, carrying the same bytes `raw` writes just wrapped differently - see `src/fileformat/cmd/CmdFormat.h`'s own header comment for exactly what each record means and what still needs an external disk-image tool - plus `sna`, a real ZX Spectrum 48K `.sna` snapshot (a 27-byte register header, with the program's own entry address planted at a reserved cell at `$FFFE`-`$FFFF` for every real/emulated loader's own "bootstrap trick", followed by a 49152-byte dump of the whole `$4000`-`$FFFF` RAM window) - see `src/fileformat/sna/SnaFormat.h`'s own header comment, and `docs/platforms.md`'s own `zx spectrum` entry for why this needs no separate target from plain `z80` - plus `amsdos`, the real 128-byte Amstrad CPC file header every disk/tape binary carries (user number, filename/extension, file type, data length/location, entry address, a 24-bit real length, and a 16-bit checksum over everything before it), followed by the same bytes `raw` writes - see `src/fileformat/amsdos/AmsdosFormat.h`'s own header comment, and `docs/platforms.md`'s own `amstrad cpc` entry for why this too needs no separate target. `z80-sms` supports the uniform set plus `sms`, and `z80-gamegear` the uniform set plus `gg`: the real 16-byte "TMR SEGA" cartridge header (signature, a checksum summing every byte before it, and a region/size byte - `$4`/`$a` for `sms`'s own "SMS Export"/8KiB defaults, `$6` for `gg`'s own "GG Export") written at whichever of the three documented header offsets (`$1ff0`/`$3ff0`/`$7ff0`, for an 8/16/32 KiB image respectively) that size calls for - see `src/fileformat/smsrom/SmsRomFormat.h`'s own header comment for exactly what's checked, and why only those three sizes are supported. Both need an image linked at `$0000`, where the cartridge ROM window starts; `z80-sms` and `z80-gamegear` always link there, and the writer rejects anything linked at another base outright. `z80` also supports `ace`, the real Jupiter Ace cassette "bytes file" layout: a 25-byte header chunk (file type, a 10-byte space-padded filename, 16-bit file length and start address, five unused 16-bit sysvar fields filled with spaces, then an XOR checksum over the whole header) followed by a data chunk (the program's own bytes, then their own XOR checksum), each chunk preceded by its own 2-byte little-endian length - see `src/fileformat/ace/AceFormat.h`'s own header comment for exactly what's in each field and where the checksum rule comes from, and `docs/platforms.md`'s own `z80-ace` entry for why this needs no separate target from plain `z80`. `z80` also supports `trs80m1boot`/`trs80m3boot`, self-booting TRS-80 Model I/Model III floppy disk images with no TRSDOS/LDOS/NEWDOS filesystem at all - a full 35-track, 89600-byte image whose boot sector (track 0, sector 0 on a Model I; track 0, sector 1 on a Model III) is hand-generated Z80 code that reads the rest of the program (track 0 only, at most 2304/2048 bytes) directly off the disk through the floppy disk controller and jumps to it - see `src/fileformat/trs80boot/Trs80BootDisk.h`'s own header comment for the exact layout and `src/bootloader/trs80/Trs80BootSector.h`'s for the boot code itself, `docs/platforms.md`'s own `trs80m1boot`/`trs80m3boot` entry, and `docs/known-bugs.md` for this format's unverified floppy-controller protocol. `z80-coleco` supports the uniform set plus `colecorom`: the same bytes `raw` writes (`ColecoLinkerFactory.cpp`'s own entry object already starts every image with the ColecoVision cartridge header - signature plus pointer table - the BIOS reads before handing off to it), padded with `0xFF` up to the nearest standard cartridge size (8/16/24/32 KiB) - see `src/fileformat/colecorom/ColecoRomFormat.h`'s own header comment for exactly what's checked and what still isn't byte-verified against real hardware. `z80-msx` supports the uniform set plus `msxrom`: the same bytes `raw` writes (the entry object from `Z80MsxEntry.h` already starts every image with the MSX cartridge header - an `"AB"` signature and an INIT vector the BIOS reads during its own cartridge scan), padded with `0xFF` up to the nearest standard cartridge size (8/16/32 KiB) - see `src/fileformat/msxrom/MsxRomFormat.h`'s own header comment. `z80-msx2` supports exactly the same formats as `z80-msx`, including `msxrom` - MSX2 cartridges use the identical header convention, so `MsxRomFormat` serves both. `z80-kaypro` supports only the uniform set - a CP/M `.com` program has no header of its own at all, so `raw` (based at `$0100` - see `Z80LinkerFactory.cpp`'s own `makeZ80KayproLinker()`) already is the real on-disk format, with no dedicated `--format` the way `colecorom`/`msxrom` are. `z80-einstein` likewise supports only the uniform set, for the same reason - see `Z80LinkerFactory.cpp`'s own `makeZ80EinsteinLinker()`. `z80-zx81` supports only the uniform set too: `raw` is the program as it is loaded into RAM (default `$6000`, `--base` moves it) and started from BASIC with `USR`, and a link whose image would reach past `$8000` is rejected, because the ZX81 can't execute code there - see `src/linker/factory/Zx81LinkerFactory.h`. `sm83-gameboy` supports the uniform set plus `gbrom`: the real Game Boy cartridge header (entry point and logo left exactly as the linked program's own, title/cartridge-type/ROM-size/RAM-size/destination-code bytes and both checksums filled in) - see `src/fileformat/gameboyrom/GameboyRomFormat.h`'s own header comment for exactly what's checked, and why only a fixed 32KB "ROM ONLY" cartridge is supported. `w65816` supports the uniform set plus `snesrom`, a minimal 32KB LoROM Super Nintendo/Super Famicom cartridge image (header and checksum pair filled in at the documented `$FFC0` offset, every interrupt vector pointing at the entry point) - see `src/fileformat/snesrom/SnesRomFormat.h`'s own header comment for exactly what's checked, and why only a single non-bankswitched LoROM bank is supported. `z80-sordm5` likewise supports
only the uniform set - a Sord M5 cartridge has no header of its own either, so `raw` (linked at
`$2000`, the M5's own fixed cartridge ROM window - see `SordM5LinkerFactory.cpp`'s own
`makeSordM5Linker()`) already is the real on-disk format. `z80-mtx` likewise supports only the
uniform set - there's no byte-exact native MTX tape/disk container documented in any source
consulted (see `docs/platforms.md`'s own `z80-mtx` entry), so `raw` (linked at `$4000`, the start
of RAM on every documented MTX configuration - see `MtxLinkerFactory.cpp`'s own `makeMtxLinker()`)
is simply the flat image a loader would place there. `z80-lynx` likewise supports only the
uniform set, for the same reason - there's no byte-exact native Lynx tape/disk container
documented in any source consulted (see `docs/platforms.md`'s own `z80-lynx` entry), so `raw`
(linked at `$6000`, the one bank code confirmed safe at power-on reset - see
`LynxLinkerFactory.cpp`'s own `makeLynxLinker()`) is simply the flat image a loader would place
there. `6809` supports the uniform set plus `decb`, the real CoCo Disk Extended Color BASIC `LOADM`/`CLOADM` binary byte stream - a sequence of blocks (a type byte, a 2-byte big-endian length, then either a load address plus that many data bytes, or an end-of-file block carrying the exec address), carrying the same bytes `raw` writes just wrapped differently - see `src/fileformat/decb/DecbFormat.h`'s own header comment for exactly what each block means. `6809-vectrex` supports the uniform set plus `vectrex`: the same bytes `raw` writes (`VectrexLinkerFactory.cpp`'s own entry object already starts every image with the GCE Vectrex cartridge header - a copyright string starting "g GCE", a music pointer, and title size/position/text - the BIOS reads before running anything else), padded with `0xFF` up to the nearest conventional non-bankswitched cartridge size (4/8/16/32 KiB) - see `src/fileformat/vectrex/VectrexFormat.h`'s own header comment for exactly what's checked and what still isn't byte-verified against real hardware. `tms320c6713` has no relocatable object format at all (see `docs/platforms.md`), so `--link` isn't supported for it. `esp8266` supports the uniform set plus `esp8266img`, esptool.py's own real ESP8266 firmware image layout (magic byte, flash-mode/size/frequency byte, entry point, one or more load-address/length/data segments, then a checksum byte) - see `src/fileformat/esp8266image/Esp8266ImageFormat.h`'s own header comment for exactly what's written, and `docs/platforms.md`'s own `esp8266` entry for what's still unverified against real hardware. `68000-amiga` supports only `hunk`, a real single-hunk AmigaOS executable `LoadSeg()` loads directly (`HUNK_HEADER`/`HUNK_CODE`/an optional `HUNK_RELOC32` block/`HUNK_END`) - unlike every other link-output-only convention on this page, AmigaOS loads a hunk at whatever address it finds free rather than a fixed one, so `HUNK_RELOC32` carries a real runtime relocation for every absolute reference the linked program embeds, not just a byte stream wrapped in a header - see `src/fileformat/amigahunk/AmigaHunkFormat.h`'s own header comment, and `docs/platforms.md`'s own `68000-amiga` entry for how those relocations are tracked through linking. |
| `--out=file` | Where to write the linked result. Omit it to write to stdout. |
| `--gc-sections` | Drops any input object's own function/global that's never reached from the entry point's own call graph (a real `extern` reference used purely to take a function's address, not to call it, still counts as reached), instead of linking every object in full. Only valid with a non-hosted `--target` (e.g. `pdp7`): each object's own cross-file-visible names (`g_`/`p_`/`fn_`, pdp7's own `G_`/`P_`/`FN_`) mark where one function/global ends and the next begins, so dropping one never removes part of another still in use - an object whose own backend gives no way to tell a same-object address reference's real target apart from any other symbol in it is linked in full regardless, the same as without this flag. |
| `--base=<word-addr>` | Links the given objects to run starting at this word address instead of the target's own ordinary default (`pdp7`: 4096, the start of the real machine's swappable "user" region; `6502`/`65c02`: 1536/`$0600`, a plain byte address for these byte-addressed targets - word and byte coincide; `atari2600`: 61440/`$F000`; `2a03`: 32768/`$8000`; `z80-zx81`: 24576/`$6000`). Only supported for `--target=pdp7`/`6502`/`65c02`/`atari2600`/`2a03`/`5200`/`z80`/`z80-zx81`/`z180`/`cortex-m33` right now. On `pdp7` this lets kernel-resident code (e.g. a boot-time entry sequence, or anything that must stay outside whatever a swappable region's own transfers might overwrite) link starting near word address 0, matching where the real kernel's own low-memory-resident code lives - the entry sequence itself (`jms FN_main; hlt` plus the shared runtime) is unchanged, so this moves *where* a program runs, not *what* runs first. Avoid literal `--base=0` for anything that makes real function calls: this runtime's own `__addr` scratch cell (used for every computed pointer dereference) sits at relative offset 9 from the entry, landing exactly on the real PDP-7's own hardware autoindex register 9 at base 0 (any *indirect* reference to word address 8 or 9 auto-increments it first - see `../../UnixV0-C/src-c/sys/s4.c`'s own header) - confirmed directly to hang real code. A small nonzero base (e.g. 16, clear of both that hazard and whatever a swappable region above it needs) is both safe and matches the real kernel's own layout, which reserves roughly that much low memory for its interrupt vector table anyway. On `6502`/`65c02` this is instead for a `--format=prodos` image meant to become a ProDOS `SYS` file, which ProDOS's own loader always enters at `$2000` (8192) regardless of the directory entry's `aux_type` - see `src/linker/factory/M6502LinkerFactory.h`'s own comment; any address above `$0600` is safe (below that collides with the frame-storage region `M6502Codegen.h`'s `frameStackBase()` reserves at `$0200-$05FF`, which `--base` doesn't move). On `atari2600` this instead picks the cartridge size for `--format=a26`: `$F000` for a 4K image, `$F800` for a 2K one - any other value is rejected by that format (see `src/fileformat/atari2600/Atari2600RomFormat.h`'s own header comment); `--format=raw`/`coff`/`elf`/`aout` accept any value, but only those two actually correspond to a real, loadable cartridge layout. On `2a03` this must be `$8000` for `--format=nes` - NROM's own fixed PRG-ROM window, the only base that format accepts (see `src/fileformat/nes/NesRomFormat.h`'s own header comment); `--format=raw`/`coff`/`elf`/`aout` accept any value. On `z80-zx81` this is where the program is loaded in RAM, which must be memory BASIC leaves alone (above RAMTOP) and below `$8000`. |

Every other flag (`--optimize`, `--dump-ir`, `--dump-asm`, `--verbose`)
applies only to compile mode. `--debug-map` applies to both - see its own
row above - and is the one `--link`-mode flag in this table.
