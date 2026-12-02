# Supported platforms

`rcc` is a compiler and linker for a small subset of C, targeting real
retro hardware through pluggable backends. Today it supports:

For the exact, up-to-date list of every target's own output-format
choices (the bullets below describe each one in prose, which can go
stale), run `rcc --list-platforms` - it prints every `--target=<name>[-<host>]`
triple and every `--platform=<name>` name this build accepts, generated
directly from each target's own `TargetLinker::outputFormats()` (or, for
the few targets with no `--link` support, `Backend::assembledFormats()`)
rather than hand-maintained. `--platform=<name>` (e.g.
`--platform=6502-dos33`) is sugar for the matching `--target`/`--format`
pair - see `docs/using.md`.

- **pdp1** — PDP-1 assembly (`src/codegen/pdp1/Pdp1Codegen.h`), a genuine
  one's-complement machine with no link/carry bit, 4096 words of address
  space (half of pdp7's), producing a bootable RIM-format paper tape
  (`--format=rim`) runnable under the `open-simh` PDP-1 simulator, or an
  octal listing (`--format=list`). `char`/`short`/`int` (18 bits) are
  fully supported, with software multiply/divide (sign-magnitude
  shift-add/shift-subtract, so programs run whether or not the machine has
  the Type 10 multiply/divide option); `&`/`|`/`^`/`<<`/`>>` on signed
  values give two's-complement results. `long`/`long long` are not
  supported (a correct multi-word carry chain needs its own
  independently-verified algorithm on a machine with no link bit at all);
  `unsigned` is reliable up to 2^17-1, not the full 2^18-1 (see
  `docs/known-bugs.md`) - all documented in `Pdp1Codegen.h`'s class
  comment. No separate-compilation/`--link` support.
  `asm { }` blocks are assembled by `Pdp1Assembler.cpp`, which accepts
  every instruction of the DEC PDP-1 Handbook (F-15D): all memory-reference
  instructions with the `i` indirect bit (including `cal`/`jda`, and both
  `mul`/`div` and the programmed `mus`/`dis` spellings of codes 54/56),
  `law`/`law i`, the skip group (`sza spa sma szo spi`, `szf f`, `szs s`,
  `skp`) and operate group (`cla cma hlt lap lat cli nop`, `clf f`,
  `stf f`, `opr`) with members combined on one line, the twelve shift and
  rotate instructions with a step count 1-9, and the in-out transfer group
  (`rpa rpb rrb ppa ppb tyo tyi cks lsm esm cbs`, Type 30 `dpy`, Type 15
  `eem`/`lem`, and `iot` with any device code for optional equipment).
  Undefined combinations, out-of-range fields and other machines'
  mnemonics are rejected with the C source line. `tests/isa/pdp1.txt` is
  the instruction manifest; `tests/run_pdp1_asm_tests.sh` runs each group
  from C under `open-simh` (encoding-only for `dpy` and raw `iot`).
- **pdp7** — PDP-7 assembly, assembled and linked into real PDP-7 binary
  formats (bootable paper tape, etc.), runnable under the `open-simh`
  PDP-7 simulator. `--format=list` prints the label table (each label in
  full), `--format=a7out` the octal listing.
  `asm { }` blocks are assembled by `Pdp7Assembler.cpp`, which accepts
  every instruction of the DEC PDP-7 User Handbook (F-75) and every
  processor, standard I/O, EAE and memory-extension symbol of the PDP-7
  Symbolic Assembler's permanent symbol table: the memory-reference
  instructions with the `i` indirect bit (`cal dac jms dzm lac xor add
  tad xct isz and sad jmp`, 13-bit addresses), `law` and the assembler's
  `lam`/`lam -N`, the operate group (`cma cml oas ral rar hlt sma sza snl
  skp spa sna szl rtl rtr cll stl rcl rcr cla clc las glk nop opr` and
  the aliases `xx sml spl ccl lat`) with members combined on one line
  under the handbook's rotate and skip-sense restrictions, the Type 177
  EAE (setup members `eae lmq lacq lacs clq abs gsm osc omq cmq` combined
  with one command: `lrs lrss lls llss als alss` with a step count 0-077,
  and `mul muls div divs idiv idivs frdiv frdivs norm norms` with an
  optional signed change to their built-in count), and the in-out
  transfers for the interrupt and trap (`ion iof iton caf iors skp7`),
  clock (`clsf clof clon`), tape reader (`rsf rcf rsa rrb rsb`), punch
  (`psf pcf psa pls psb`), keyboard and teleprinter (`ksf krb tsf tcf tls
  tts`), Type 30D display and light pen (`dxc dxl dxs dyc dyl dys dsf dcf
  dlb`), Type 148 memory extension (`sem eem lem emir`), and `iot`, `opr`
  and `eae` with a raw field for optional devices and other
  microprograms. PDP-7 Unix's `sys` (`cal i`) with its system call
  numbers, and the `clls`/`ecla` EAE microprograms, are accepted too.
  Undefined combinations, out-of-range fields and other machines'
  mnemonics are rejected with the C source line. In a separate-compilation
  object an external symbol in an instruction or data word is relocated by
  addition, so `lac sym+5` keeps its offset. `tests/isa/pdp7.txt` is the
  instruction manifest; `tests/run_pdp7_asm_tests.sh` runs each group from
  C under `open-simh` (encoding-only for the display, light pen, keyboard,
  `iton` and raw `iot`).
- **8086** — 16-bit real-mode 8086 assembly (NASM syntax), producing a
  bare flat binary loaded/entered at `kI8086BaseAddress` (`0x1000`) with
  no boot-sector/BIOS loading convention of any kind (building a bootable
  image from it is out of scope for this project), or (`--format=elf`) a
  minimal flat ELF executable — same single-blob model as every other
  format here (no section/symbol tables), and incomplete the way
  `--format=aout` is: a real ELF loader expects 32-bit protected-mode
  code, not 16-bit real mode, so this is for tooling that just needs to
  recognize the file as ELF. `int` is 16 bits, `long` 32 and `long long` 64
  (multi-word arithmetic built from 16-bit operations); a pointer is a 16-bit
  offset into the one 64 KB segment the program lives in (CS=DS=ES=SS=0 for
  the bare binary), so pointer arithmetic is plain 16-bit arithmetic.

  The in-process assembler (`I8086Assembler.cpp`, NASM syntax) covers the
  whole Intel 8086/8088 instruction set: byte and word registers, every
  effective address (`[bx+si+disp]` and the other 23 forms), segment
  overrides written `es:[...]` or `[es:...]` (or a segment-prefix mnemonic
  alone on a line), `byte`/`word`/`far` operand sizes, the string
  instructions with `rep`/`repe`/`repne` (on the same line or alone on the
  line before), `lock`, near/short/far `jmp`/`call` (direct, through a
  register, through memory, and `segment:offset`), `ret`/`retf` with a pop
  count, every conditional-jump alias, `loop`/`loope`/`loopne`/`jcxz`,
  `int`/`int3`/`into`/`iret`, `in`/`out`, the decimal-adjust group, and
  `esc` for coprocessor opcodes. A literal number picks the shortest
  displacement/immediate form; a symbol always gets the 16-bit one. A
  conditional jump whose target is beyond ±127 bytes becomes the reversed
  jump around a near `jmp`; `jmp short`, `loop` and `jcxz` are short only
  and an out-of-range target is an error, as is any immediate, displacement,
  port or interrupt number that doesn't fit its field. Undocumented opcodes
  (`pop cs`, `mov cs`, `salc`, ...), 8087 mnemonics and 80386 instructions
  and registers are rejected with an error naming the instruction. rcc
  also accepts `movb ax, [mem]`/`movb [mem], ax` (an older spelling of
  `mov al, [mem]`/`mov [mem], al`) and `callf [mem]` (`call far [mem]`).
  `tests/isa/x86_8086.txt` lists every form with its encoding (from the
  Intel 8086 Family User's Manual and the 80286 Programmer's Reference
  Manual, bytes cross-checked against NASM).

  Tests: `tests/run_tests.sh --target=8086` (and `8088`, `8086-dos`,
  `i286`, `i286-dos`) runs every C test program under `qemu-system-i386`,
  driven through its gdb stub by `tests/qemu_8086_run.py` - the flat
  binary is placed in memory and entered at `0000:1000` (or, for the DOS
  targets, at offset `0x100` of a `.com`-style segment, with the result
  read from the `INT 21h`/`4Ch` exit call), with no BIOS or boot sector
  involved. `tests/x86_8086_assembler_test.cpp` checks every manifest
  entry, `tests/run_i8086_asm_tests.sh` assembles every manifest group
  through C `asm { }` blocks, checks every rejection's error line and
  text, and executes instruction-level programs (`tests/i8086/exec/`)
  under the same qemu runner, and `tests/i8086_link_test.py` and
  `tests/run_link_tests.sh` cover separate compilation.
- **8088** — a deliberate, software-identical alias for `8086`: the
  8088's one real difference (an 8-bit external data bus) is invisible
  to every instruction this compiler could emit, so `--target=8088`
  reuses the 8086 backend outright.
- **8086-dos** — the same `I8086Codegen` backend as `8086`/`8088` (every instruction it
  emits is identical), but targeting a real MS-DOS `.com` program instead of a bare
  flat binary: `--format=raw` (and `--link --format=raw`) produce exactly the
  plain-bytes program a `.com` file is - DOS's own loader already makes CS=DS=ES=SS
  the one segment the process gets (the PSP) and gives it a valid stack before the
  entry point ever runs, so unlike `8086`'s own entry stub there's no segment/stack
  setup at all. Loaded/entered at `kI8086DosBaseAddress` (`0x100`, where DOS always
  loads a `.com`), and exits via `INT 21h` function `4Ch` instead of `hlt`, with the low
  byte of main's return value as the exit status (see
  `I8086Codegen::generate()`'s and `I8086LinkerFactory.cpp`'s own `dosAbi`/
  `kDosEntryAsm` comments). Gets its own reserved COFF machine ID, `kI8086DosCoffMachine`
  (`0x0D86`), distinct from plain `8086`'s `0x0086`, since the two entry/exit
  conventions are link-incompatible - `GenericLinker`'s machine-type check is what
  catches an attempt to `--link` one target's objects against the other's entry
  object. `src/rt/msdos/` provides an `INT 21h` runtime library - console
  I/O (`dos_putchar`/`dos_puts`/`dos_print`/`dos_getchar`/`dos_gets`/
  `dos_kbhit`), file I/O (`dos_create`/`dos_open`/`dos_close`/`dos_read`/
  `dos_write`/`dos_delete`/`dos_rename`/`dos_seek`, each returning a
  non-negative result on success or a negated DOS error code on failure),
  date/time (`dos_date_year`/`_month`/`_day`/`_weekday`,
  `dos_time_hour`/`_minute`/`_second`/`_hundredths`), the command tail
  (`dos_cmdline_len`/`dos_cmdline_char`, read straight out of the PSP at
  absolute addresses `0x80`/`0x81` - a `.com` program's own DS already is
  the PSP segment), and `dos_exit` - the same role `src/rt/apple2/`'s
  ROM/ProDOS-MLI wrapper plays for `6502`/`65c02`. Deliberately not
  provided: environment-block access and `INT 21h`/48h-4Ah (DOS memory
  allocation), both of which hand back a real-mode *segment* that a C
  pointer (a 16-bit offset in the program's own segment) can't reach.
  Every staging global is a full `int`, read/written through `[g_name]`
  inside `asm { }`, never bare `g_name`; a function number or byte
  argument that has to land in one specific byte of a register is folded
  into one `mov ax/dx, imm16`, or extracted from one with
  `and ax, 255`/`shr ax, 8` where DOS packs two fields into one register;
  and this C subset's own number literals are decimal-only
  (no `0x` hex, unlike the asm-text grammar inline `asm { }` blocks use),
  so `dos_exit()`'s `INT 21h`/`4Ch` is built from `19456 + code`, not
  `0x4C00 + code` - see `docs/language.md`'s own `NUMBER` note.

  `src/rt/pcbios/` is a second, independent runtime library for this same `8086-dos`
  target/ABI, for an IBM 5160 (PC/XT)-class machine calling the BIOS directly instead of
  going through DOS. Grouped by interrupt: `INT 10h` video (`pcbios_set_mode`/
  `pcbios_set_cursor_shape`/`pcbios_putchar`/`pcbios_puts`/`pcbios_set_cursor`/
  `pcbios_cursor_row`/`pcbios_cursor_col`/`pcbios_write_attr`/`pcbios_write_char`/
  `pcbios_select_active_page`/`pcbios_scroll_up`/`pcbios_scroll_down`/
  `pcbios_clear_screen`/`pcbios_peek_char`/`pcbios_peek_attr`/`pcbios_get_video_mode`/
  `pcbios_get_video_columns`/`pcbios_get_video_page`/`pcbios_write_pixel`/
  `pcbios_read_pixel`/`pcbios_write_string`), `INT 11h`/`INT 12h` equipment/memory-size
  (`pcbios_equipment`/`pcbios_memory_size_kb`), `INT 13h` disk, one 512-byte sector at a
  time (`pcbios_disk_reset`/`pcbios_disk_read`/`pcbios_disk_write`/`pcbios_disk_verify`/
  `pcbios_disk_changed`/`pcbios_disk_last_status`/`pcbios_disk_get_params`
  plus its own decode-only accessors `pcbios_disk_cylinders`/`pcbios_disk_heads`/
  `pcbios_disk_sectors_per_track`/`pcbios_disk_count`/`pcbios_buf_get`/`pcbios_buf_set`),
  `INT 14h` serial (`pcbios_serial_init`/`pcbios_serial_send`/`pcbios_serial_receive`/
  `pcbios_serial_receive_status`/`pcbios_serial_line_status`/`pcbios_serial_modem_status`),
  `INT 16h` keyboard (`pcbios_getchar`/`pcbios_haskey`/`pcbios_key_shift_status`),
  `INT 17h` printer (`pcbios_printer_putchar`/`pcbios_printer_init`/`pcbios_printer_status`),
  `INT 1Ah` time/date (`pcbios_get_system_time`/`pcbios_time_midnight_flag`/
  `pcbios_time_ticks_high`/`pcbios_time_ticks_low`/`pcbios_set_system_time`/
  `pcbios_get_rtc_time`/`pcbios_rtc_hour_bcd`/`pcbios_rtc_minute_bcd`/
  `pcbios_rtc_second_bcd`/`pcbios_rtc_dst_flag`/`pcbios_set_rtc_time`/
  `pcbios_get_rtc_date`/`pcbios_rtc_century_bcd`/`pcbios_rtc_year_bcd`/
  `pcbios_rtc_month_bcd`/`pcbios_rtc_day_bcd`/`pcbios_set_rtc_date`), plus its own
  `pcbios_exit` (the one DOS call this library still makes - a `.com` process needs
  `INT 21h`/`4Ch` to hand control back to DOS regardless of which runtime library it
  otherwise uses). `EGA`/`VGA`-only `INT 10h` services (palette, character generator,
  alternate select) and `INT 15h` (PC/XT-era cassette interface and AT-and-later services)
  are out of scope - see `pcbios.h`'s own closing comment for exactly why. Still
  `8086-dos`, not a separate target: rcc never builds a boot sector (see this entry's own
  `8086`/`8088` note and `docs/known-bugs.md`), so a BIOS-calling program still needs DOS
  (or an emulator standing in for it, such as DOSBox-X) to get the CPU into real mode with
  the BIOS resident and the program loaded at all - it just never calls back into DOS for
  video/keyboard/disk I/O once running. Its own staging globals are named with a
  `pcbios_` prefix (`pcbios_rt_w` through `pcbios_rt_w5`, `pcbios_rt_disk_buf`,
  `pcbios_rt_ptr`, unlike `msdos.c`'s own bare `rt_w`/`rt_w2`/`rt_w3`), so a program can
  link both libraries together - `examples/8086-pcxt/` does exactly that, for one
  `dos_create()` call - without two conflicting definitions of the same global.
  `pcbios_disk_read()`/`pcbios_disk_write()` point `INT 13h` at `pcbios_rt_disk_buf` via a
  bare `mov bx, g_pcbios_rt_disk_buf` with no segment override - this only works because a
  `.com` program's `ES` still equals `DS` exactly as DOS set it at load, and this library
  never changes `ES` - and assume the disk's cylinder count fits in one byte (any floppy
  geometry; not a 256-or-more-cylinder hard disk). `INT 13h` can return status 6 ("disk
  changed") on the very next operation after a write or media insert on real/emulated
  floppy hardware; the documented recovery (`pcbios_disk_reset()`, then retry once) is in
  `pcbios.h`'s own header comment, not `docs/known-bugs.md` - it's real `INT 13h`
  behavior, not a defect in this wrapper. `pcbios_write_string()` is the one function that
  needs `bp` as a general-purpose register (`INT 10h`/`13h`'s own `ES:BP` string pointer);
  `bp` is this dialect's own frame pointer (`I8086Codegen.cpp`), so it's saved with `push
  bp` and restored with `pop bp` around the call, inside the same `asm { }` block - any
  future wrapper that needs `bp` for a BIOS call has to do the same, or every local
  variable access for the rest of the caller's own function corrupts silently.
  `tests/run_pcbios_tests.sh` runs every function in this library for real under DOSBox-X
  (`brew install dosbox-x`/`apt-get install dosbox-x`) - video/keyboard/equipment/memory-
  size/time/date against a mounted host directory, disk I/O against an
  `imgmake`-created blank floppy image mounted via `imgmount` (not a boot sector or
  anything bootable). One gotcha this surfaced: a test program can't be named `shift` (or
  any other of `COMMAND.COM`'s own internal command names, like `dir`/`copy`/`type`) -
  DOS runs its own internal command instead of ever launching a same-named external
  `.com` at all.

  `src/rt/abios/` is a third runtime library for this target: a client for IBM's Advanced
  BIOS (ABIOS), the request-block interface PS/2 Model 50/60/70/80 firmware provides
  alongside the conventional BIOS `src/rt/pcbios/` wraps, built from IBM's "PS/2 and PC
  BIOS Interface Technical Reference" (May 1988). No emulator available to this project
  (DOSBox-X, QEMU) implements ABIOS, so the library has never run against real ABIOS
  firmware.

  `abios_init()` follows the manual's real-mode initialization: `INT 15h`/`04h` and `05h`
  build the System Parameters Table and Initialization Table (with DS pointing at a RAM
  extension terminator header, signature AA55h and length 0), then the library builds a
  Common Data Area (Logical ID k's Device Block and Function Transfer Table pointers at
  8*k, data pointers stored downward from Data Pointer 0), allocates Device Blocks and
  Function Transfer Tables from a 6144-byte pool, calls every Initialization Table entry's
  Initialize Device Block and Function Transfer Table routine with CX/DX/DS set as the
  manual specifies, nulls the entries of any routine that fails, and converts the data
  pointers ABIOS stored as physical addresses into segment:offset form. Every device the
  table reports is initialized if it fits (48 Logical IDs, 32 entries, 16 data pointers).
  A `.com` program has one segment whose offset 0 is the PSP, while ABIOS takes the
  Common Data Area as a segment alone, so the anchor segment is computed at runtime as
  the first paragraph boundary inside the Common Data Area's array.

  Requests use the ABIOS Transfer Convention: one 256-byte Request Block, a far call
  through the Common Start Routine with the anchor, Request Block pointer and 8
  placeholder bytes on the stack. Only single-staged functions complete this way.
  Multistaged ones (Return Code 0001h/0002h/0005h/0009h) need the caller to field the
  device's hardware interrupt and call its Interrupt routine, which the library doesn't
  do; that excludes the data-transfer functions of Diskette, Disk, Keyboard, Parallel
  Port, Asynchronous Communications, System Timer and Pointing Device, NMI Continuous
  Read, and the Real-Time Clock's alarm, periodic and update-ended interrupts. Typed
  wrappers cover every single-staged function of Video (Read Device Parameters,
  Reset/Initialize, ROM fonts, save/restore environment, character blocks, alpha loads,
  palette and color registers), Real-Time Clock (parameters, 24-hour mode, interrupt
  cancels, read/write time and date), System Services (A20 enable/disable, speaker), NMI
  (enable/disable), NVRAM (parameters, read, write, checksum), DMA (parameters,
  arbitration levels, status, abort, memory/I/O transfers, verify), POS (stored and
  dynamic read/write) and Keyboard Security (password, invocation/match/filter bytes,
  enable). `abios_ping()` issues Return Logical ID Parameters to any Logical ID. The
  single-staged configuration and status functions of the other devices are reachable
  through the generic `abios_rb_begin()`/`abios_rb_set_*()`/`abios_rb_start()` interface.
  System Services' Switch To Real Mode only applies to a protected-mode caller and isn't
  wrapped.

  `tests/run_abios_tests.sh` checks a warning-free build, a client calling every public
  function, link determinism, and the exact bytes of the transfer convention call, the
  init routine call (its far pointer read through `cs:` while DS holds the anchor) and
  the `INT 15h` register setup. It then runs `tests/abios/init_test.c` and
  `request_test.c` under DOSBox-X against `tests/abios/mock_abios.h`, a mock ABIOS
  written from the same manual that hooks `INT 15h`, implements an init routine and a
  Common Start Routine, records every Request Block it receives and writes through the
  buffer pointers it is given. Those checks confirm the library matches this reading of
  the manual; they can't confirm real firmware behaves the same way.
- **i286** — the 80286, one step up the same family `8086`/`8086-dos` already sit in
  (not grown-up-a-generation the way `i386` is a step beyond `8086` - the 80286 is still
  a 16-bit real-mode-compatible chip, just with a larger instruction set and an
  additional protected mode this backend's codegen never enters). `I286Codegen`
  (`src/codegen/x86_8086/I286Codegen.h`) is a thin subclass of `I8086Codegen`: it
  inherits `generate()` - and the real-mode entry/exit sequence `dosAbi_` picks between -
  completely unchanged, the same relationship `I486Codegen` has to `I386Codegen`. Every
  instruction `--target=8086`'s own codegen ever emits is already valid 80286 machine
  code, so there's no codegen difference at all; the only thing that differs is which
  assembler an i286 program's generated text (or an `asm { }` block's own text) goes
  through - `I8086Assembler.cpp`'s `assembleI286()`/`assembleI286Object()`/
  `assembleI286DebugMap()` additionally accept the instructions genuinely new at the
  80286 over the plain 8086: `pusha`/`popa`, `push` of an immediate (`6A` for a number in
  -128..127, else `68`; `pushb` is rcc's spelling of the `6A` form), 2-/3-operand `imul`
  with an immediate, a shift/rotate by an immediate count other than 1, `bound`,
  `enter`/`leave`, `insb`/`insw`/`outsb`/`outsw`, and the protected-mode/descriptor-table
  group `lgdt`/`sgdt`/`lidt`/`sidt`/`lldt`/`sldt`/`ltr`/`str`/`lmsw`/`smsw`/`clts`/`arpl`/
  `lar`/`lsl`/`verr`/`verw` - every one of which `assembleI8086()`
  still rejects with a clear "needs --target=i286" error (see `I8086Assembler.cpp`'s own
  `require286()`), the variant gate that keeps a plain `8086`/`8088`/`8086-dos` compile
  from ever silently depending on one. The undocumented `loadall` opcode some 80286
  steppings have is deliberately not implemented: it isn't in the Intel 80286
  Programmer's Reference Manual, its opcode and register layout differ between
  steppings, and this project only encodes documented, architectural instructions.

  `--target=i286-dos` is the exact same `dosAbi=true` MS-DOS `.com` variant
  `8086-dos` already is, reusing `I8086LinkerFactory.cpp`'s `makeI8086DosLinker()`
  unchanged (and plain `i286` reuses `makeI8086Linker()`) - `i286`/`i286-dos` share
  `8086`/`8086-dos`'s exact COFF machine IDs, base addresses (`kI8086BaseAddress`/
  `kI8086DosBaseAddress`), and entry/exit stubs, since nothing about either ABI differs
  for this chip. This also means an `i286`/`i286-dos` program links freely against a
  plain `8086`/`8086-dos` object or library with no rebuild needed (confirmed by
  `examples/i286-dos/`, which links against `src/rt/pcbios/pcbios.lib` and
  `src/rt/msdos/msdos.lib` exactly as they come out of `8086-dos`'s own build, unmodified)
  - the 80286 is a strict superset, so there's nothing a dedicated i286 runtime library
  would need that `pcbios`/`msdos`/`abios` don't already provide. `predefinedMacros`
  defines both `__8086__` and `__80286__` for `i286`/`i286-dos` (plus `__MSDOS__` for the
  latter), the same "base family macro plus this part number's own" pattern `65c02`
  (`__6502__`+`__65C02__`) already uses.

  `tests/i286_assembler_test.cpp` and the 80286 entries of `tests/isa/x86_8086.txt`
  check every added instruction's encoding (from the 80286 Programmer's Reference Manual,
  cross-checked against NASM's `CPU 286`) and that the 8086 targets reject each one.
  `tests/i286/*.c` and the whole shared C suite run under `tests/run_tests.sh
  --target=i286`/`i286-dos`, executed by qemu the same way as `8086`. `tests/i8086/exec/`
  executes the general additions (`push` immediate, `pusha`/`popa`, `imul` immediate,
  shifts by an immediate, `enter`/`leave`, `bound`, `outsb`/`insb`) and the part of the
  system group that runs in real mode (`smsw`/`lmsw`/`clts`/`lgdt`/`sgdt`/`lidt`/`sidt`).
  `lldt`/`sldt`/`ltr`/`str`/`lar`/`lsl`/`verr`/`verw`/`arpl` raise invalid-opcode in real
  mode and this backend never enters protected mode, so those are checked by encoding
  only; and qemu models a 386-class CPU, so 80286-specific behaviour (such as `LGDT`
  loading only 24 bits of the base) isn't reproduced - see `docs/known-bugs.md`.
  `examples/i286-dos/` is a `pcbios`/`msdos`-based "hello world" like
  `examples/8086-pcxt/`, plus one `asm { pusha \n popa }` block, run under DOSBox-X.
- **6502** — 6502 assembly (own dialect; `src/codegen/m6502/M6502Assembler.h`),
  a bare flat binary loaded/entered at `$0600`, no OS/I/O conventions, on
  a CPU with three 8-bit registers, no hardware multiply/divide, and
  branches limited to ±127 bytes (see `M6502Codegen.h`'s header comment
  for the workarounds, including recursion: the real stack is only used
  for `JSR`/`RTS`; every Local/Param lives in a software frame reached
  through a zero-page frame pointer). `tests/run_tests.sh --target=6502`
  runs against a real 6502 core via `py65` (`pip install py65`).
  `--link --format=dos33`/`prodos` wrap the same linked bytes in an
  Apple ][ DOS 3.3/ProDOS metadata convention - see `docs/using.md`'s
  own `--format` row and `src/rt/apple2/` for a ROM/ProDOS-MLI call
  runtime library built on top of this target. `--link --format=prg`
  wraps the same linked bytes in the Commodore VIC-20/C64/PET load-
  address convention instead - see `src/rt/vic20/` (`--base=4097`,
  `$1001`, the unexpanded VIC-20's own BASIC-program start address;
  `examples/6502-vic20/` for a worked "hello world") and `src/rt/c64/`
  (`--base=2049`, `$0801`, the C64's own BASIC-program start address;
  `examples/6502-c64/`) - both KERNAL call runtime libraries built on
  top of this target, duplicated between the two directories rather
  than shared even though they call the identical jump-table addresses
  (see `src/rt/c64/c64.h`'s own header comment for why). `--link
  --format=atari` wraps the same linked bytes in the Atari 400/800 DOS
  binary-load segment convention instead - see `src/rt/atari400/` for a
  CIO call runtime library built on top of this target (`--base=8192`,
  `$2000`; `examples/6502-atari400/`). Atari's CIO needs an IOCB number in
  the X register, unlike every other 6502 runtime library here (which
  only ever touch the accumulator), so the assembler supports `ldxi`
  (immediate-only `LDX`, opcode `$A2`) for loading it (see
  `M6502Assembler.cpp`'s own `encodeInstr()` comment); there is still no
  `STX`/`TAX`/indexed addressing or other X-register support. `--link
  --format=ssd` wraps the same linked bytes in a real Acorn DFS
  single-sided disc image instead - see `src/rt/bbc/` for an MOS-call
  runtime library built on top of this target (`--base=6400`, `$1900`,
  `PAGE`, the BBC Micro's own user-program start address once the Disc
  Filing System is in use - the DFS workspace sits just below it,
  between the OS's own fixed `$0E00` and `$1900`, on a Model B; a Master
  with HAZEL filing-system RAM instead starts user programs at `$0E00`,
  not modeled here; `examples/6502-bbc/`). MOS's own calling convention
  needs a block/string address split across X (low byte) and Y (high
  byte), unlike every ROM/KERNAL/CIO call above (which touch at most X),
  so the assembler also supports `ldyi_hi` (the high-byte counterpart of
  `ldai_hi`, added alongside `ldxi_hi` for symmetry) for loading Y, plus
  absolute-addressing `ldx`/`ldy` (real opcodes `$AE`/`$AC`) for loading
  X/Y from a *dynamic* byte (not a compile-time constant or a label's own
  address) - OSBGET/OSBPUT/OSFIND's own file-handle argument, learned only
  at run time from OSFIND's own return value in A (see
  `M6502Assembler.cpp`'s own `encodeInstr()` comment). There is still no
  `STX`/`STY`/`TAX`/`TXA`/`TAY`/`TYA` or indexed addressing, so an MOS
  call whose own documented result comes back in X or Y rather than A
  (most "read a system variable" OSBYTE calls, and OSWORD's INKEY-with-
  time-limit convention) can't be read back into C-visible state - see
  `src/rt/bbc/bbc.h`'s own header comment for exactly which calls that
  rules out. `bbc.c` implements console/screen output (`OSWRCH`/
  `OSASCI`/`OSNEWL`, plus `MODE`/`COLOUR`/`GCOL`/`PLOT`/cursor-position
  VDU sequences through `OSWRCH`), keyboard input (`OSRDCH`), a curated
  set of documented action-only `OSBYTE` calls (Escape enable/acknowledge,
  keyboard auto-repeat, buffer flushing, vertical sync), `*` command
  invocation (`OSCLI`), sound (`SOUND`/`ENVELOPE` via `OSWORD` 7/8), and
  file I/O (`OSFIND`/`OSBGET`/`OSBPUT`/`OSGBPB`/`OSFILE`); OSARGS and
  OSGBPB's own disc-title/directory-listing functions (5-8) are left out
  for the same X/Y-readback reason, and every undocumented or
  X/Y-returning OSBYTE/OSWORD call is left out rather than guessed.
- **atari2600** — same 6502 instruction encoding and dialect as `6502`
  above (the real Atari 2600 uses a 6507, electrically a 6502 with its
  top address pins removed - no instruction-level difference this
  compiler emits anything for), but a genuinely different memory map,
  not just a different `--format`: the machine has only 128 bytes of RAM
  total, at `$0080`-`$00FF`, and `$0000`-`$003F` is the TIA's own
  write-only register mirror (`VSYNC`/`WSYNC`/`COLUBK`/etc.) rather than
  RAM at all. Linking a plain `6502` object here (or vice versa) would
  silently alias the compiler's own zero-page scratch cells onto TIA
  hardware instead of failing to link, so `atari2600` gets its own
  distinct machine ID (`kM6502Atari2600CoffMachine`) that `--link`
  actively rejects a mismatch against - see `M6502Codegen.h`'s own
  `zeroPageBase()`/`frameStackBase()` comments for exactly where
  everything moves to (`$0080`-`$00AF` for the pseudo-registers/wide-value
  buffers, `$00B0`-`$00FF` - 80 bytes - for the frame-storage bump
  allocator) and why that's still not a full fix: the 2600's real
  hardware stack (`JSR`/`PHA`/`PLA`) shares those same physical 128
  bytes via incomplete address decoding, an inherent property of the
  chip no software placement can route around. `--link --format=a26`
  produces a bare, headerless 2048- or 4096-byte cartridge ROM image
  (`--base=$F000` for 4K, `$F800` for 2K) with the NMI/RESET/IRQ vectors
  written into its own last 6 bytes, loadable directly by any emulator
  that reads a `.bin`/`.a26` file (Stella) - see `src/fileformat/
  atari2600/Atari2600RomFormat.h`'s own header comment. No bankswitching
  support (a program over 4096 bytes is rejected, not split across
  banks) and no runtime library: real 2600 "graphics" means racing the
  beam - writing TIA registers in cycle-exact sync with the TV scanline -
  which no C compiler's ordinary codegen can promise, so there's no
  text/sprite output a runtime library could offer. `examples/
  6502-atari2600/` is the closest thing to a "hello world" that's
  actually honest about that limit: a single inline-`asm` poke of
  `COLUBK` (TIA's background-color register) followed by the halt loop
  codegen emits after `main()` returns, painting the whole screen one
  solid color on real/emulated hardware - verified in CI only against
  that fixed register value and, separately
  (`tests/run_atari2600_tests.sh`), by linking/running a plain
  non-graphical program in py65's bare 6502 core, which simulates no
  TIA/RIOT hardware at all.
- **2a03** — same 6502 instruction encoding and dialect as `6502` above
  (the NES's 2A03 is electrically a 6502 core plus a built-in APU and
  controller-I/O ports, and lacks BCD mode - no instruction-level
  difference this codegen does anything with, since it never emits
  `sed`/decimal `ADC`/`SBC` anyway). Unlike `atari2600`, there's no
  memory-map hazard to work around: the NES has a real, uncontended 2KB
  RAM at `$0000`-`$07FF`, so `2a03` reuses plain `6502`'s own zero-page/
  frame-storage layout unchanged (see `M6502Codegen.h`'s own header
  comment). It still gets its own distinct machine ID
  (`kM6502Nes2A03CoffMachine`), the same `--link` cross-target-mismatch
  protection as `atari2600`'s, kept even without a real hazard to guard
  against, since `2a03`'s own fixed load address (`$8000`, NROM's PRG-
  ROM window) differs from plain `6502`'s (`$0600`). `--link
  --format=nes` produces a real iNES ROM image (the de facto standard
  every NES emulator reads): a 16-byte header (signature, PRG-ROM size,
  CHR-ROM size - always 0, meaning CHR RAM, since this project drives no
  PPU graphics - and two mapper/mirroring flag bytes, always 0, mapper 0/
  NROM) followed by a fixed, non-bankswitched 32KB PRG-ROM bank mapped
  straight onto `$8000`-`$FFFF`, with the NMI/RESET/IRQ vectors written
  into its own last 6 bytes - see `src/fileformat/nes/NesRomFormat.h`'s
  own header comment. No bankswitching support (a program over 32762
  bytes is rejected) and no runtime library: real NES graphics/sound
  need the PPU/APU driven cycle-by-cycle in sync with the video signal,
  the same "racing the beam" problem as the 2600's TIA, so there's no
  text/sprite/audio output a runtime library could offer. `examples/
  6502-2a03/` goes one step further than `atari2600`'s solid-color poke,
  since there's real RAM to exercise: it sums `1..10` in an ordinary C
  `for` loop, then pokes the result into a fixed zero-page scratch cell
  so a test can read it back - verified in CI only against that
  computed value and, separately (`tests/run_2a03_tests.sh`), by linking/
  running a plain non-graphical program in py65's bare 6502 core, which
  simulates no PPU/APU/mapper hardware at all.
- **65c02** — WDC W65C02S, same platform choices as `6502` (load address `$0600`,
  zero-page pseudo-registers, `dos33`/`prodos`/`prg`/`atari`/`ssd` formats), with its own
  assembler (`M65C02Assembler.h`) covering the whole W65C02S instruction set: all 212 defined
  opcodes, including the Rockwell/WDC bit instructions (`rmb0`-`7`, `smb0`-`7`, `bbr0`-`7`,
  `bbs0`-`7`) and `wai`/`stp`. Relative to `6502`, whose assembler handles only the mnemonic/
  operand combinations its codegen and runtime libraries use, it adds every NMOS addressing
  mode (immediate, zero page, zero page,X/Y, absolute,X/Y, (zp,X), (zp),Y, accumulator) for
  every instruction, plus the CMOS additions: `stz`, `tsb`, `trb`, `bra`, `phx`/`plx`/`phy`/
  `ply`, `inc a`/`dec a`, (zp) addressing for `ora`/`and`/`eor`/`adc`/`sta`/`lda`/`cmp`/`sbc`,
  `jmp (abs,X)`, and `bit` immediate/zp,X/abs,X. Syntax, inside the shared rccasm grammar
  (which has no `#` and no `(v,x)`): `ldai v`/`ldai_hi v` for an immediate's low/high byte (for
  every instruction with an immediate form: `adci`, `biti`, `cmpi`, `cpxi`, ...); `lda v`,
  `lda v, x` for absolute; `lda.z v`, `lda.z v, x` for zero page; `lda (zp)`, `lda (zp+x)`,
  `lda (zp), y`; `jmp (v)`, `jmp (v+x)`; `asl`/`asl a` for the accumulator. The `6502`
  dialect's `ldaind`/`staind`/`jmpi`/`stzp` spellings are aliases, so any `6502` asm block
  assembles unchanged. The 44 reserved opcodes (fixed-length NOPs) have no mnemonic; `db`
  writes them. Codegen emits `stz` to zero a zero-page pseudo-register and `bra` in a call
  through a function pointer; the rest is reachable through `asm { }`. Inside an asm block an
  assembly error names its C source line. In object formats, a branch must target a label in
  the same object, a zero-page operand must be a constant, and `ldai_hi` of a relocatable
  address plus an offset that isn't a whole number of pages is rejected (the low byte's carry
  isn't known until link time). `tests/isa/m65c02.txt` lists every form with its encoding,
  checked byte-for-byte by `tests/m65c02_assembler_test.cpp`. Programs run on py65's 65C02 core
  through `tests/m65c02_sim.py`, which adds the `bbr`/`bbs`/`stp` opcodes py65 lacks:
  `tests/run_tests.sh --target=65c02`, `tests/run_m65c02_asm_tests.sh` (asm blocks, rejected
  asm, and execution of the CMOS instructions) and `tests/m65c02_link_test.py` (separately
  compiled objects) all execute on it.
- **68000** — Motorola MC68000 assembly in standard Motorola syntax
  (`M68kAssembler.h`, which parses it itself rather than through the
  shared grammar), a bare flat binary loaded/entered at `$1000` with no
  boot ROM/vector table (the test harness sets PC directly). The
  assembler implements the whole MC68000 instruction set: MOVE/MOVEA/
  MOVEQ/MOVEM/MOVEP, MOVE to/from SR and CCR (from CCR is 68010-only and
  rejected), MOVE USP, LEA/PEA/EXG/SWAP/EXT/LINK/UNLK, ADD/ADDA/ADDI/ADDQ/
  ADDX and the SUB family, CMP/CMPA/CMPI/CMPM, MULU/MULS/DIVU/DIVS (word),
  NEG/NEGX/CLR/NOT/TST, ABCD/SBCD/NBCD/TAS, AND/OR/EOR and their immediate
  forms including to CCR/SR, all eight shifts/rotates in register,
  immediate-count and memory forms, BTST/BCHG/BCLR/BSET (dynamic and
  static), BRA/BSR/Bcc with 8- and 16-bit displacements, DBcc, Scc,
  JMP/JSR, CHK, TRAP/TRAPV, RTS/RTR/RTE, RESET, STOP, NOP and ILLEGAL,
  across all twelve addressing modes (Dn, An, (An), (An)+, -(An),
  d16(An), d8(An,Xn), abs.W, abs.L, d16(PC), d8(PC,Xn), #imm), each
  instruction accepting only the modes the manual allows for its
  operand. 68010/68020+ instructions and addressing modes, FPU and MMU
  instructions are rejected; the reserved line-A/line-F opcode words are
  reachable only as `dc.w` data. `tests/isa/m68k.txt` lists every form
  with its encoding (checked against GNU objdump's 68000 disassembler),
  checked byte-for-byte by `tests/m68k_assembler_test.cpp`; `asm { }`
  coverage, rejected asm and real execution of asm blocks are in
  `tests/run_m68k_asm_tests.sh`, and separately compiled objects in
  `tests/m68k_link_test.py`. `int`/`long` are 32 bits: `*` is built from
  three MULU.W partial products and `/`/`%` are a bit-serial 32-bit
  divide (the 68000 has only 16-bit multiply/divide), with a real
  variable-count shift, real signed `CMP.L`+`Bcc`, and a real hardware
  stack (`A7`, `JSR`/`RTS`). Programs, asm blocks and linked objects all
  run on `qemu-system-m68k -cpu m68000`.
- **mc68328** — the Motorola/Freescale MC68328 "DragonBall" SoC (the chip
  in the original Palm Pilot). Its CPU core is an MC68EC000, whose
  instruction set is exactly the MC68000's; the chip's differences from a
  plain 68000 are its memory-mapped on-chip peripherals (chip selects, PLL,
  UART, LCD controller, timers, RTC), which a bare compile never touches.
  The backend has its own codegen (`MC68328Codegen.cpp`) and object machine
  ID, and emits the same Motorola-syntax assembly as `68000`;
  `MC68328Assembler.h` assembles it with the same full MC68000 instruction
  encoder as `68000`'s `M68kAssembler.h` (every instruction, addressing mode
  and rejection rule listed in the `68000` entry above apply unchanged,
  `asm { }` blocks included, guarded by `__MC68328__`). Code generation
  matches `68000`'s: `*` is built from three MULU.W partial products, `/`/`%`
  are a bit-serial 32-bit divide, a local array initializer naming a
  function stores its address as an immediate. The difference is the
  program layout: a whole-program `--format=raw` image (and a `--link`ed
  one, whose entry object the linker synthesizes) starts with a real
  two-longword reset vector table at address 0 (`dc.l` initial SSP
  `$100000`, `dc.l _start`), since the DragonBall's chip-select A maps
  address 0 at reset and the CPU fetches its initial SSP/PC from there;
  `_start` also reloads `sp` explicitly. `tests/isa/mc68328.txt` lists
  every form with its encoding (generated independently of
  `tests/isa/m68k.txt` and checked against GNU objdump's 68000
  disassembler), checked byte-for-byte by
  `tests/mc68328_assembler_test.cpp`; `asm { }` coverage, rejected asm and
  real execution are in `tests/run_mc68328_asm_tests.sh`, and separately
  compiled objects in `tests/mc68328_link_test.py`. qemu has no
  DragonBall/Palm machine, so programs run on `qemu-system-m68k -M none
  -cpu m68000` (the closest model of the 68EC000 core), loaded at address
  0 with no PC-forcing: the CPU's own reset exception starts them from the
  image's vector table.
- **pdp11** — DEC PDP-11/70 machine code, assembled in process
  (`Pdp11Assembler.h`), as a bare flat binary loaded/entered at `$1000`
  (octal 010000) that stops with `HALT` (with a `BR` safety net in case a
  simulator's `HALT` just resumes); main's return value is in `R0`. The
  assembler covers the PDP-11/70 instruction set from the PDP-11
  Processor Handbook: every double-operand, single-operand (word and
  byte), branch, condition-code, trap and program-control instruction,
  EIS (`MUL`/`DIV`/`ASH`/`ASHC`/`XOR`/`SOB`/`SXT`/`MARK`), `SPL`,
  `MFPI`/`MTPI`/`MFPD`/`MTPD`, `RTT`, and the FP11 floating point
  processor (`LDF`/`STF`/`ADDF`/.../`LDCIF`/`STCFI`/`LDEXP`/`STST`, with
  their D/L spellings). Instructions only other models have (`MFPS`/
  `MTPS`, `MFPT`, `CSM`, `TSTSET`/`WRTLCK`, FIS `FADD`/..., the CIS
  string/decimal set, the 11/60's `MED`/`LDUB`/`XFC`) are rejected as
  "isn't a PDP-11/70 instruction". Operands use MACRO-11 syntax in all
  eight addressing modes — `Rn`, `(Rn)`/`@Rn`, `(Rn)+`, `@(Rn)+`,
  `-(Rn)`, `@-(Rn)`, `X(Rn)`, `@X(Rn)` — plus the PC forms `#n`, `@#a`,
  `a` (PC relative) and `@a`; FP11 accumulators are `ac0`-`ac5` (or
  `f0`-`f5`). Numbers are decimal, octal with a leading 0, or hex with
  0x, and `.` is the current instruction's address. `asm { }` blocks
  are checked by this assembler (not the shared grammar) and an error
  names the C source line. `tests/isa/pdp11.txt` lists every form with
  its encoding (checked by `tests/pdp11_assembler_test.cpp`);
  `tests/pdp11/asm/` runs the instructions from C `asm { }` blocks on
  open-simh's `pdp11` set to an 11/70 (only `WAIT` is checked by
  encoding alone), `tests/pdp11/asm_errors/` checks rejected asm, and
  `tests/pdp11_link_test.py` links separately compiled objects
  (`coff`/`elf`/`aout`). `int` is 16 bits; every value in flight lives
  in `R0`/`R1` (with `R2` for a computed address), `R5` is the frame
  pointer and `SP` the hardware stack (`JSR PC`/`RTS PC`). `*`/`/`/`%`
  use EIS `MUL`/`DIV`; a `long`/`long long` value is kept on the stack
  as 2/4 words, and multiplying or dividing two of them isn't supported.
  `tests/run_tests.sh --target=pdp11` runs the shared C tests on the
  same simulator.
- **z8000** — Zilog Z8000 assembly (own dialect; `Z8000Assembler.h`), the
  unsegmented Z8002 variant (a flat 64KB address space; the segmented
  Z8001 isn't targeted), a bare flat binary loaded/entered at `$1000`,
  halting via `HALT`. `int` is 16 bits; every value in flight lives in
  `r0`/`r1` (with `r2` for a computed address), `r13` is the
  software frame pointer and `r15` is the real hardware stack pointer
  (`PUSH`/`POP`/`CALL`/`RET` all use it directly). Every branch/call/jump
  targets a full 16-bit absolute address (`JP cc,addr`/`CALL addr`), not
  the Z8000's own short PC-relative `JR`/`CALR`, so (unlike the PDP-11
  backend) no branch ever needs a short-range workaround. `MULT`/`DIV`
  use the real hardware register-pair convention (`r0:r1`, with the
  multiplier/divisor in a third register); `<<`/`>>` loop one bit at a
  time via `RLC`/`RRC` (rotate-through-carry) rather than the Z8000's own
  native variable-count `SDL`/`SDA` dynamic shift. `long`/`long long`
  add/subtract/compare/bitwise/shift work (ripple-carry across stacked
  words, using the Z8000's real two-operand `ADC`/`SBC`); multiply/divide
  on them isn't implemented (a deliberate scope cut, matching the
  PDP-11 backend's own identical cut — see `Z8000Codegen.cpp`'s own
  `genWideMul()`/`genWideDivMod()` comment). No pip-installable Python
  Z8000 core exists, so this backend isn't run by `make test` either —
  see `docs/known-bugs.md`.
- **cp1610** — General Instrument CP1610 assembly (own dialect;
  `CP1610Assembler.h`), the CPU inside the Mattel Intellivision, targeted
  here as a bare processor with no machine/runtime (no accessible,
  simulator-runnable Intellivision machine exists without copyrighted
  EXEC/GROM ROM images this project can't bundle — see
  `docs/known-bugs.md`). A genuinely unusual 1975-era design: *word*-
  addressed, not byte-addressed (every memory location holds one full
  16-bit value; `char`/`short`/`int` are all one native word — the same
  convention `pdp7`/`pdp10` use), with no indexed/displacement
  addressing mode at all (only Direct, `@Rn`, `@Rn+`, `@Rn-` and
  Immediate), no multiply or divide instruction (`*`/`/`/`%` are
  software shift-and-add/shift-and-subtract loops — see
  `CP1610Codegen.cpp`'s own `genMul()`/`genDivMod()`), no `OR`
  instruction (`|` is synthesized via De Morgan's law from `AND`/`COM`),
  and shift/rotate instructions that only shift by 1 or 2 bits in one
  instruction, and only on `r0`-`r3`. `r4` is the software frame
  pointer, `r5` is `JSR`'s own real link register (every prologue's
  first instruction is `PSHR r5`), `r6` is the real hardware stack
  pointer (`PSHR`/`PULR`), and a `PULR r7` is this CPU's own documented
  "return" idiom (there's no dedicated instruction for it, since `r7`
  is the real PC). A computed call is built from a direct write to
  `r7` (there's no register-indirect call instruction either) with a
  by-hand-pushed return address, rather than `JSR`. `long`/`long long`
  multiply/divide isn't implemented (a deliberate scope cut, matching
  the Z8000/PDP-11 backends' own identical cut, and even more
  justified here given there's no hardware multiply/divide for a
  native-width value either). No pip-installable Python CP1610 core
  exists, so this backend isn't run by `make test` either — see
  `docs/known-bugs.md`.
- **pdp10** — DEC PDP-10 machine code for the KL10 instruction set,
  assembled in process (`Pdp10Assembler.h`), as a bare flat binary
  loaded/entered at `010000` octal that stops with `HALT` (`JRST 4,`).
  The assembler covers every KL10 mnemonic in the DECsystem-10/
  DECSYSTEM-20 Processor Reference Manual's Appendix A: full-word,
  half-word, Boolean and logical-test families in every mode, fixed and
  double integer arithmetic, single, double and G floating point,
  shifts and rotates, byte instructions (LDB/DPB/ILDB/IDPB/IBP/ADJBP),
  stack and subroutine instructions, the JRST and JFCL function
  mnemonics, EXTEND and its string/conversion words, the TOPS-10/
  TOPS-20 MUUO names, the pre-KS10 in-out instructions (device codes
  0-0774 or APR/PI/PAG/CCA/TIM/MTR) and the KL10 internal in-out
  mnemonics (APRID, WRFIL, SWPIA, RDTIME, ...). KS10-only mnemonics
  (UMOVE, RDIO, WRAPR, ...), the KA10/KI10-only RSW and the JRST
  functions the KL10 executes as MUUOs are rejected. Operands are
  `ac,E` or `E`, with E written `y`, `y(x)`, `i y` (MACRO-10's `@y`) or
  `[x+y]`; numbers are decimal, octal with a leading 0, or hex.
  `tests/isa/pdp10.txt` lists every form with its encoding;
  `tests/pdp10/asm/` runs nearly every instruction from C `asm { }`
  blocks on open-simh's `pdp10` (a KS10), and checks the ones a KS10
  can't run on KL10 terms (MUUOs, long-mode and G floating, KL10
  in-out, XBLT, MAP, JEN/XJEN/XPCW, the remaining EXTEND words) by their
  encoded words. `char`/`short`/`int` are all one 36-bit word (not
  byte-addressable — the same convention as `pdp7`); `long` is 2 words,
  `long long` is 4. An ACn and memory word n (0-17 octal) are the same
  storage; `AC1`/`AC2`/`AC3` hold the values in flight, `AC16` is the
  frame pointer and `AC17` the stack pointer for `PUSHJ`/`POPJ`/`PUSH`/
  `POP`. `PUSH` increments before storing, so the stack grows upward: a
  Param sits below the frame pointer, a Local above it. `*` uses `MUL`
  (the single-length product is in `AC+1`), `/`/`%` use `IDIV`.
  Unsigned compares split into a same-sign case (a signed `SUB`) and a
  differing-sign case (decided by which operand has bit 0 set); unsigned
  `/`/`%` is a 36-bit restoring shift-subtract loop. Every jump takes a
  full 18-bit address. `long`/`long long` multiply/divide isn't
  implemented. Objects (`coff`/`elf`/`aout`) use the ad hoc machine ID
  `0x1010` and link with `--link --format=raw` (relocations add to the
  18-bit address field). open-simh's `pdp10` crashes on any memory
  `d`/`e` command, so the test harnesses (`tests/run_tests.sh
  --target=pdp10`, `tests/run_pdp10_asm_tests.sh`,
  `tests/pdp10_link_test.py`, all via `tests/pdp10_rim10.py` or the same
  encoding) load programs as RIM10B paper tape with `load -r` and read
  results from the accumulators.
- **stm8** — STMicroelectronics STM8 assembly in ST syntax, assembled to real STM8 machine code
  (`STM8Assembler.h`) for the memory map of the STM8S208: a flash image starting at `$8000`
  with the 32-entry interrupt vector table (`INT` entries; reset enters `_start`, every other
  vector an `IRET`), and globals in RAM from `$0000`. The startup code sets SP to `$17FF`,
  zeroes all 6KB of RAM (it is undefined at power-on), runs the global initializers and calls
  `main`, whose result is left in `x` in a `jra` halt loop. The assembler covers the whole
  PM0044 instruction set: every LD/LDW/LDF/MOV/EXG/CLR/PUSH/POP form, the byte ALU and
  read-modify-write groups in all addressing modes (short/long direct, `(x)`/`(y)`, short/long
  offset, `(off,sp)`, `[ptr.w]`, `([ptr.w],x)`, `([ptr.w],y)`), ADDW/SUBW/CPW, the word shifts
  and rotates, MUL/DIV/DIVW, RLWA/RRWA/SWAPW, BSET/BRES/BCPL/BCCM/BTJT/BTJF, CALL/JP in every
  mode, CALLR, every JRxx condition, CALLF/JPF/RETF/INT with 24-bit addresses and `.e`
  pointers, and the flag, interrupt and halt instructions; forms the manual says don't exist,
  out-of-range values and out-of-range relative branches are errors. `tests/isa/stm8.txt` lists
  every form with its encoding. `int` is 16 bits; values in flight live in fixed two-byte RAM
  cells with `x`/`y` as transit registers, and frames on a software frame stack below the
  1KB hardware stack (overflow of either is not checked). Every multi-byte value is
  big-endian, as `LDW` stores it. `/`/`%` use `DIVW`; `long`/`long long` arithmetic, multiply
  and divide included, is byte-serial through `a`. Up to 4KB of RAM is available for globals;
  code must end below `$10000` (16-bit CALL/JP), and both limits are checked. Objects
  (`coff`/`elf`/`macho`/`aout`) use the ad hoc machine ID `0x5708`, keep RAM as a separate
  reservation, and link with `--link --format=raw`. Programs run from reset on ucsim's STM8
  simulator (`ucsim_stm8`, or `sstm8` in older sdcc releases) with RAM pre-filled with `$A5`:
  `tests/run_tests.sh --target=stm8` and `tests/run_stm8_asm_tests.sh` (via
  `tests/stm8_sim.py`).
- **m16c**/**m30626fjpfp** — Renesas M16C/60 assembly assembled to real
  M16C machine code (`M16cAssembler.h`), a bare flat binary loaded/entered
  at `$0400`, one shared backend for the M16C/60 core and any chip built on
  it; `--target=m30626fjpfp` (the Renesas M30626FJPFP) is a
  software-identical alias, since the chip's real hardware differences
  (on-chip peripherals, memory size) are invisible to any instruction this
  compiler emits. The assembler covers the whole M16C/60 instruction set
  (the R8C/Tiny set is the same): every MOV form (`:G`/`:Q`/`:S`/`:Z`,
  `dsp:8[SP]`), MOVA, MOVLL/MOVHL/MOVLH/MOVHH, LDE/STE, XCHG, PUSH/POP
  (`:G`/`:S`/`#IMM`), PUSHM/POPM, PUSHC/POPC, PUSHA, LDC/STC (and STC PC),
  LDINTB, LDCTX/STCTX, LDIPL, STZ/STNZ/STZX; ADD/ADC/ADCF/SUB/SBB/CMP/TST/
  AND/OR/XOR/NOT/NEG/ABS/INC/DEC/EXTS in all their formats, ADD #IMM,SP;
  MUL/MULU, DIV/DIVU/DIVX, DADD/DADC/DSUB/DSBB; ROT/SHL/SHA by `#IMM4` or
  R1H, SHL.L/SHA.L, ROLC/RORC; all fourteen bit instructions in every
  bit-addressing mode plus BCLR/BSET/BNOT/BTST:S and BMcnd (dest and C);
  JMP.S/.B/.W/.A (sizeless `jmp` picks by distance), JSR.W/.A, JMPI/JSRI
  .W/.A, JMPS/JSRS, Jcnd for every condition, ADJNZ/SBJNZ, ENTER/EXITD,
  RTS/REIT; SMOVF/SMOVB/SSTR/RMPA; BRK/INT/INTO/UND/WAIT/NOP/FSET/FCLR.
  `tests/isa/m16c.txt` lists every form with its encoding. `int` is 16
  bits; values live in the 16-bit general registers (`R0`-`R3`) and address
  registers (`A0`/`A1`), with frames built by ENTER/EXITD, calls by JSR.A
  (a 20-bit relocation under separate compilation), `MUL.W` for `*` and
  `DIVU.W`/`DIV.W` for `/`/`%`. `long`/`long long` add/subtract/bitwise/
  shift/compare are multi-word ADC/SBB/ROLC/RORC sequences; `long`/`long
  long` multiply/divide is a compile error. Programs run on
  `tests/m16c_sim.py` (this project's own instruction-level M16C/60
  simulator, written from the manual - no third-party M16C simulator is
  wired in): `tests/run_tests.sh --target=m16c`, `tests/m16c_link_test.py`
  and `tests/run_m16c_asm_tests.sh` execute on it. Formats: `m16c-raw`/
  `-coff`/`-elf`/`-aout`.
- **m32c** — real Renesas M32C assembly (`M32cAssembler.h`), a bare flat
  binary loaded/entered at `$0400`. M32C is Renesas's 32-bit-register
  extension of the M16C/R8C family: it keeps the M16C's 16-bit instruction
  subset and register file (`R0`-`R3` general, `A0`/`A1` address, `SP`,
  `FB`) binary-upward-compatible, and additionally lets `R0`/`R2` and
  `R1`/`R3` be read/written together as the 32-bit pairs `R2R0`/`R3R1`.
  `int` stays 16 bits, matching M32C's own C ABI (binary-compatible with
  M16C code); `long`/`unsigned long` (32 bits) use the real `R2R0`/`R3R1`
  pair registers and the `*L` instruction family (`MOVL`/`ADDL`/`MULL`/
  `DIVUL`/`DIVXL`/...) directly, unlike M16C's manual word-at-a-time
  carry-chain loop - `long`/`unsigned long` multiply and divide, which
  M16C can't do at all, work here. `long long` (64 bits) has no
  corresponding hardware and keeps the M16C-style multi-word loop for
  add/sub/bitwise/shift/compare; `long long` multiply/divide is a hard
  compile error (see docs/known-bugs.md). The assembler's own dialect also
  covers bit manipulation (`BSET`/`BCLR`/`BTST`/`BNOT`), multiple-register
  stack save/restore (`PUSHM`/`POPM`), and the compound frame helpers
  `ENTER`/`EXITD`/`REIT`, each as a real M32C instruction used for its real
  hardware effect (not real M32C object code: the opcode bytes are this
  project's own). Formats: `m32c-raw`/
  `-coff`/`-elf`/`-aout`, same shape as `m16c`'s. No verified M32C
  simulator/emulator exists, so `tests/run_tests.sh --target=m32c` is
  compile-only (see docs/known-bugs.md); no runtime library or example
  exists either, for the same reason (no documented board target this
  project could implement real I/O against without inventing behavior).
- **r32c** — real Renesas R32C assembly (`R32cAssembler.h`), a bare flat
  binary loaded/entered at `$1000`. R32C is Renesas's own successor to the
  M32C, documented as mnemonic/register-file compatible with its M16C/M32C
  ancestors rather than a new ISA: this backend keeps M32C's exact register
  file (`R0`-`R3` general, `A0`/`A1` address, `SP`, `FB`, plus the 32-bit
  pairs `R2R0`/`R3R1`) and the same instruction groups
  (`M32cAssembler.h`'s own byte/word/dword arithmetic/logic/shift/compare,
  `BSET`/`BCLR`/`BTST`/`BNOT`, `PUSHM`/`POPM`, `ENTER`/`EXITD`/`REIT`), each
  a real R32C instruction used for its real hardware effect but with this
  project's own invented opcode byte (the same approach M32C takes). The
  one place this
  backend's own dialect diverges from M32C's: every absolute-address
  operand (a jump/call target, or a label reference naming a global) is a
  full 32-bit field here, not M32C's invented 16-bit one, reflecting the
  wider linear address space the "R32C" name itself denotes. `int` stays
  16 bits, matching the shared M16C/M32C/R32C family C ABI; `long`/
  `unsigned long` use the `R2R0`/`R3R1` pair registers and the `*L`
  instruction family exactly as M32C does, so `long`/`unsigned long`
  multiply and divide work here too; `long long` has no corresponding
  hardware and keeps the M16C/M32C-style multi-word loop for add/sub/
  bitwise/shift/compare, with multiply/divide a hard compile error (see
  docs/known-bugs.md). Formats: `r32c-raw`/`-coff`/`-elf`/`-aout`, same
  shape as `m32c`'s. No verified R32C simulator/emulator exists, so
  `tests/run_tests.sh --target=r32c` is compile-only (see
  docs/known-bugs.md); no runtime library or example exists either, for
  the same reason (no documented board target this project could
  implement real I/O against without inventing behavior).
- **8080** — real Intel 8080 assembly/machine code (`I8080Assembler.h`),
  a bare flat binary loaded/entered at `$0100`. Values live in fixed
  memory cells (like 6502's zero-page pseudo-registers, but without the
  addressing-mode restriction, since `LHLD`/`SHLD` take any absolute
  address); the real hardware stack (`PUSH`/`POP`, `CALL`/`RET`) saves
  one operand across evaluating the other. No hardware multiply/divide
  and no overflow flag (`<`/`<=`/`>`/`>=` use a sign-bit bias trick
  instead of 6502/68000's N-xor-V fixup). Tested against a real,
  independent Z80 core (`pip install z80-python`) — valid since the Z80
  is object-code compatible with the 8080 and this backend's code never
  reads the P flag. The assembler covers the complete documented 8080
  instruction set (all 244 defined opcodes): MOV/MVI/LXI, LDA/STA/LHLD/
  SHLD, LDAX/STAX (BC/DE only), XCHG, the eight ALU operations in
  register/M and immediate forms, INR/DCR, INX/DCX/DAD, DAA, the four
  rotates, CMA/STC/CMC, PUSH/POP (B/D/H/PSW), XTHL/SPHL/PCHL, JMP/CALL/
  RET with all eight conditions each, RST 0-7, IN/OUT (ports 0-255),
  EI/DI, HLT and NOP, all usable from `asm{}`; the twelve undocumented
  opcodes are never emitted. Z80 and 8085 mnemonics, wrong register
  pairs, out-of-range immediates/addresses/ports and 8-bit operands that
  would need a relocation are compile errors naming the offending `asm{}`
  line. `tests/isa/i8080.txt` lists every encoding, checked by
  `tests/i8080_assembler_test.cpp` and `tests/run_i8080_asm_tests.sh`,
  whose `tests/i8080/exec/` programs and `tests/i8080_link_test.py`'s
  multi-object programs run on a real 8080 core (open-simh's `altair`,
  via `tests/i8080_sim.py`).
- **Altair 8800** — `--target=8080` plus `src/rt/altair/`'s 88-2SIO
  and front-panel runtime library (`altair.h`/`altair.c`), via `IN`/`OUT`.
  The 2SIO sits at base address `$10`, the address MITS's own software,
  Altair BASIC and CP/M's BIOS assume, and carries two MC6850 ACIAs: port
  A (the console) at control/status `$10`, data `$11`, and port B at
  control/status `$12`, data `$13`. For each port the runtime covers the
  raw status/control/data registers, ACIA initialization (master reset
  plus a mode byte built from the clock-divide, word-format,
  transmit-control and receive-interrupt fields, with
  `ALTAIR_SIO_MODE_DEFAULT` matching MITS's own bootstrap loader: divide
  by 16, 8 data bits, no parity, 2 stop bits), the framing/overrun/parity
  error bits and clearing them, and blocking `putc`/`puts`/`getc` plus a
  non-blocking `kbhit`. The baud rate itself is jumper-selected on the
  board, not programmable. The front panel's sense switches (A8-A15) are
  read at port `$FF`, the address the 2SIO manual reserves for them. No
  other Altair hardware is standard enough across real S-100 setups to
  give a single fixed address (disk controllers and memory-mapped video
  are optional add-ins), so the runtime stops there. No native file/disk
  format either - a real Altair loads a flat binary (the same
  `--format=raw` this project already has) off the front panel or a paper
  tape, with no bootstrap convention of its own to emulate.
  `tests/run_altair_rt_tests.sh` runs the console, sense-switch and
  initialization paths on open-simh's `altair` simulator (a real 8080
  core with its own 2SIO model), and checks the exact port traffic of
  the control, error and port-B functions on `z80-python` with
  `read_port`/`write_port` callbacks standing in for the 2SIO;
  `examples/8080-altair/test.py` runs the example the same way as plain
  `8080` above.
- **IMSAI 8080** — `--target=8080` plus `src/rt/imsai/`'s SIO-2 serial
  runtime library (`imsai.h`/`imsai.c`): console I/O through the SIO-2
  board's data port (`$02`) and status port (`$03`) via `IN`/`OUT`, the
  convention Lifeboat CP/M's own BIOS and the IMSAI SIO-2 emulators
  (IMSAI8080esp, z80pack's imsaisim) assume at the board's default jumper
  address. The SIO-2's 8251 USART numbers its ready bits the other way
  round from the Altair 2SIO's 6850 ACIA above (bit 0 is transmit-ready,
  bit 1 is receive-ready), so this is a distinct status-bit convention,
  not just a different port pair. Same "one board, no single fixed
  address for the rest of the bus" caveat as Altair 8800 above, and no
  native file/disk format either, for the same reason. Tested the same
  way as plain `8080` above, with `read_port`/`write_port` callbacks
  standing in for the SIO-2 (`examples/8080-imsai/test.py`).
- **Heathkit H8** — `--target=8080` plus `src/rt/h8/`'s console runtime
  library (`h8.h`/`h8.c`): console I/O through the H8-4 serial card's
  console UART at base port `$E8` (data register) / `$ED` (line status
  register) via `IN`/`OUT`. Unlike the Altair/IMSAI's add-in S-100 boards,
  the H8's own proprietary 50-pin bus has one standard serial path to a
  terminal, but Heath's own H8-4/H8-5 card manuals survive only as
  unreadable scanned images, so this runtime instead follows the base
  address and 8250-compatible register layout documented by the SEBHC
  Heath8080A project's own H8 emulator (`design_io.html`/`design_h8.html`
  at sebhc.github.io/sebhc/project8080/). No native file/disk format
  either - a real H8 loads a flat binary (the same `--format=raw` this
  project already has) off the front panel, with no bootstrap convention
  of its own to emulate. Tested the same way as plain `8080` above, with
  `read_port`/`write_port` callbacks standing in for the console UART
  (`examples/8080-h8/test.py`), and directly against `h8.c`'s own
  primitives (`tests/run_h8_rt_tests.sh`). The front-panel display/switches
  and the H8-5 cassette interface are also standard H8 hardware, but the
  sources above give only isolated facts about them (one front-panel
  control bit, one pair of cassette port numbers), not a register map
  complete enough to implement without inventing behavior, so this runtime
  leaves them out.
- **Intellec 8/MOD 80** — `--target=8080` plus `src/rt/mod80/`'s console
  runtime library (`mod80.h`/`mod80.c`): console I/O through the
  resident monitor's own console UART at data port `$00` / status port
  `$01` via `IN`/`OUT`, following the `TTI`/`TTO`/`TTS`/`TTC` port
  equates and the busy-wait polarity (both ready bits are *clear*-means-
  ready, the opposite sense from the H8's LSR above) and the byte-wise
  `CMA` data complementing in Bill Beech's OCR transcription of Intel's
  own MON-80 V3.0 monitor source (`mon8_80v30.asm`, linked from
  retrotechnology.com/restore/mon80_proms.html). Also supports
  `--format=hex` (`src/fileformat/hex/IntelHexFormat.h`): standard Intel
  HEX ASCII records, the same byte layout the monitor's own tape
  `W`(rite)/`R`(ead) commands punch and read, and the same name/format
  the PIC16/PIC18 codegens already write for a single compiled file (see
  `PIC16Assembler.cpp`'s own `toIntelHex()`) - this is that format's
  first `--link`-level `FileFormatKind`, reached through `GenericLinker`
  the same way `raw`/`coff`/`elf`/`aout` are. Tested the same way as
  plain `8080` above, with `read_port`/`write_port` callbacks standing in
  for the console UART and a small from-spec Intel HEX parser decoding
  `--format=hex`'s own output before running it (`examples/8080-mod80/
  test.py`), and directly against `mod80.c`'s own primitives
  (`tests/run_mod80_rt_tests.sh`). The transcribed monitor source also
  equates ports for a PROM-programmer module and a paper-tape reader/
  punch sharing status port `$01` with the console, but its own
  checksum-verification branch for the tape `R` command reads as
  inconsistent between its own comment and its own code, so this runtime
  leaves tape I/O out rather than guess at it.
- **Sol-20** — `--target=z80` plus `src/rt/sol20/`'s runtime library
  (`sol20.h`/`sol20.c`): console I/O through the on-motherboard SDI serial
  port's status port (`$F8`) and data port (`$F9`) via `IN`/`OUT`, plus a
  memory-mapped Display RAM (`$CC00`-`$CFFF`, a 64-column by 16-row grid
  laid out exactly like `src/rt/trs80/`'s TRS-80 video RAM) and the
  keyboard data port (`$FC`)/auxiliary status port (`$FA`), all addressed
  per Section VIII ("Theory of Operation") of the Sol Systems Manual
  (bitsavers, `730000_Sol_Systems_Manual_Jan1978.pdf`). Unlike the
  Altair/IMSAI's add-in S-100 boards, these are standard motherboard
  hardware present on every real Sol-20, with a single fixed address
  across machines. The front-panel sense switches (`$FF`) are also
  covered; the parallel port and the separate cassette-tape (CDI) UART are
  not, kept out of scope the same way the H8 above leaves out its
  cassette interface. No native file/disk format either - a real Sol-20
  loads a flat binary (the same `--format=raw` this project already has)
  off the front panel, a cassette, or paper tape through its SOLOS/CONSOL
  monitor's own "load" command, with no bootstrap convention of its own
  to emulate. Tested on `z80-python` (not plain `8080` substitution, since
  this is the real Z80 backend), with `read_port`/`write_port` callbacks
  standing in for the SDI serial port (`examples/z80-sol20/test.py`).
- **z80** — real Z80 assembly/machine code (`Z80Assembler.h`), its own
  independent backend (unlike the `8086`/`8088` alias) since it uses
  Z80-only instructions: real 16-bit `ADD HL,rr`/`SBC HL,rr`, direct
  `LD rr,(nn)` for BC/DE/SP, and register-targeted `RL r`/`RR r`.
  `long`/`long long` multiply, divide and modulo run as bit-serial loops
  over the `wa*`/`wb*`/`wr*` scratch cells. Programs run on
  `z80-python`'s Z80 core. The assembler covers Zilog's complete
  documented Z80 instruction set (UM0080): every 8-bit and 16-bit load
  including (IX+d)/(IY+d), I and R; PUSH/POP of BC/DE/HL/AF/IX/IY; EX
  DE,HL, EX AF,AF', EXX and EX (SP),HL/IX/IY; the LDI/LDIR/LDD/LDDR and
  CPI/CPIR/CPD/CPDR block group; the eight 8-bit ALU operations and
  INC/DEC on a register, an immediate, (HL), (IX+d) and (IY+d); DAA, CPL,
  NEG, CCF, SCF, NOP, HALT, DI, EI, IM 0/1/2; 16-bit ADD/ADC/SBC HL, ADD
  IX/IY and INC/DEC; the accumulator rotates, RLC/RRC/RL/RR/SLA/SRA/SRL,
  RLD/RRD; BIT/SET/RES; JP/JR/DJNZ/CALL/RET with their conditions, JP
  (HL)/(IX)/(IY), RETI, RETN, RST; and IN/OUT with immediate and (C)
  ports plus the INI/INIR/IND/INDR/OUTI/OTIR/OUTD/OTDR block group. It
  also accepts the undocumented IXH/IXL/IYH/IYL halves (LD, INC, DEC and
  the ALU group), SLL, IN F,(C) and OUT (C),0, but not the DD CB/FD CB
  forms that also copy into a register or the duplicate ED opcodes.
  Memory operands are written in brackets (`ld a, [ix+5]`, `jp [hl]`,
  `out [c], a`), and `af'` names the alternate AF. 8080 and Z180
  mnemonics, wrong operand combinations, register names used as values,
  Zilog's parenthesized memory syntax, out-of-range immediates,
  displacements, bit numbers, ports, restart addresses and JR/DJNZ
  distances, and 8-bit fields or relative branches that would need a
  relocation are compile errors naming the offending `asm{}` line.
  `tests/isa/z80.txt` lists every encoding (cross-checked against SDCC's
  `sdasz80` and z80-python's disassembler), checked by
  `tests/z80_assembler_test.cpp` and `tests/run_z80_asm_tests.sh`, whose
  `tests/z80/exec/` programs run every instruction group on z80-python
  (`tests/z80_sim.py`, with loopback/counter I/O ports);
  `tests/z80_link_test.py` runs multi-object programs. Also supports `--format=cmd` (see `docs/using.md`'s own
  `--format` row and `src/rt/trs80/` for a TRS-80 Model I/III runtime
  that writes straight to video RAM - no ROM/DOS call needed, since
  this backend's full `T*` pointer support reaches an absolute address
  directly). `--target=z80-coleco` is the same backend under a
  different `--target` name (same "one ISA, several platform
  conventions" pattern as `8086-dos`): a ColecoVision cartridge instead
  of a TRS-80 `/CMD` load module, linked by
  `src/linker/factory/ColecoLinkerFactory.cpp` against a BIOS-readable
  cartridge header (a `$55AA`/`$AA55` signature and pointer table, not
  a plain `call fn_main`) and written out via `--format=colecorom`
  (see `docs/using.md`'s own `--format` row and
  `src/fileformat/colecorom/ColecoRomFormat.h`). Its VDP/controller/
  sound hardware is entirely port-mapped (`IN`/`OUT`, not a memory
  address), reached from `src/rt/coleco/`'s runtime through `IN`/`OUT`
  in `asm{}` blocks.
- **z80-msx** — the same `z80` backend under its own `--target` name
  (same pattern as `z80-coleco`): an MSX cartridge instead of a
  ColecoVision one, linked by `src/linker/factory/MsxLinkerFactory.cpp`
  against a BIOS-readable cartridge header (an `"AB"` signature and an
  INIT vector, not a plain `call fn_main` - the MSX BIOS scans every
  slot's own $4000/$8000 for that signature during boot) and written out
  via `--format=msxrom` (see `docs/using.md`'s own `--format` row and
  `src/fileformat/msxrom/MsxRomFormat.h`). Unlike `z80-coleco`'s runtime,
  `src/rt/msx/` reaches hardware entirely through documented MSX BIOS
  `CALL` entry points (CHPUT/CHGET/GTSTCK/WRTVDP/WRTVRM/RDVRM/WRTPSG/
  INITXT) rather than raw `IN`/`OUT` - a cartridge's own INIT routine
  runs with the BIOS still mapped and "live", unlike a ZX Spectrum
  `.sna` snapshot which boots straight past it. Every address/register
  convention is cross-checked against the Konamiman MSX2 Technical
  Handbook's own BIOS listing; one exception is GTSTCK's own direction
  *encoding* (how its 0-8 output maps to a direction), which no source
  consulted states - `msx_joystick()` returns that byte raw, undecoded,
  rather than guess (see `src/rt/msx/msx.h`'s own header comment). There
  is no MSX BIOS ROM dump bundled with this project (shipping one would
  mean bundling copyrighted firmware), so CI verifies the calling
  convention only - each BIOS entry point patched with a bare `RET` in
  an independent Z80 core (`z80-python`), not real BIOS behavior.
- **z80-msx2** — a separate `--target` for MSX2, same backend/cartridge convention as `z80-msx`
  (`src/linker/factory/MsxLinkerFactory.cpp`'s `makeMsxLinker()` is reused unchanged - MSX2
  cartridges use the identical `"AB"` signature/INIT vector header, so there's nothing a
  dedicated linker factory would do differently) and the same `--format=msxrom`. `src/rt/msx2/`
  reproduces every `src/rt/msx/` MSX1 primitive under the same name (MSX2 is backward compatible
  with the full MSX1 MAIN-ROM BIOS table, at the same addresses) rather than sharing that
  directory - the same "each machine gets its own runtime, even when it overlaps almost
  completely" precedent `src/rt/sms/` vs `src/rt/gamegear/` and `src/rt/vic20/` vs `src/rt/c64/`
  already set - plus a handful of MSX2-only primitives verified against the same Konamiman MSX2
  Technical Handbook Appendix 1 BIOS listing `z80-msx` cites (cross-checked against the openMSX
  project's own `mcp-openmsx` mirror of that appendix): `msx2_vdp_read_status()` (VDPSTA, SUB-ROM
  `$0131`, reading any of the V9938's S#0-S#9 status registers, unlike MSX1's RDVDP which always
  reads S#0), `msx2_set_screen_mode()` (CHGMDP, SUB-ROM `$01B5`, selecting any of screen modes
  0-8 including the V9938-only graphic modes 5-8, with the palette reinitialized), and
  `msx2_get_palette()`/`msx2_set_palette()` (GETPLT/SETPLT, SUB-ROM `$0149`/`$014D`, reading or
  writing one of the V9938's 16 programmable palette entries). A SUB-ROM routine's address can't
  be `call`ed directly - these all stage their call through EXTROM (`$015F`, in MAIN-ROM, the
  same way any MSX1 entry point is `call`ed), which performs the inter-slot switch into SUB-ROM
  itself. `msx2_vram_read()`/`msx2_vram_write()` (NRDVRM/NWRVRM, `$0174`/`$0177`) are MAIN-ROM
  entries reached directly, extending `msx_vram_read()`/`msx_vram_write()`'s TMS9918A-era 14-bit
  (16KB) VRAM address range to the full 16-bit (64KB) range HL can hold - not the V9938's complete
  128KB, since Appendix 1 never states how NRDVRM/NWRVRM would address anything past what HL
  alone reaches (see `src/rt/msx2/msx2.h`'s own header comment, and `docs/known-bugs.md`). As
  with `z80-msx`, there is no MSX2 BIOS ROM dump bundled with this project, so CI verifies the
  calling convention only, patching each entry point (including EXTROM itself, for the SUB-ROM
  primitives - SUB-ROM is never mapped into the test's flat address space at all) with a bare
  `RET` in `z80-python`.
- **z80-kaypro** — a separate `--target` (same shape as `z80-coleco`/`z80-msx`): the Kaypro II,
  a Z80/CP/M 2.2 portable computer. Unlike every machine convention above, this one is a real OS
  ABI, not hardware: a Kaypro II program is a CP/M `.com` file, loaded by the CCP at `$0100`
  (256) with no header at all - `--format=raw` (the only format this target offers; see
  `docs/using.md`'s own `--format` row) already writes exactly that. `Z80LinkerFactory.cpp`'s
  `makeZ80KayproLinker()` builds the entry object accordingly: no stack setup (the CCP has
  already pointed SP at its own small reserved stack below the BDOS by the time a `.com`
  program gets control, per the CP/M 2.2 Interface Guide, the same "trust the caller's own
  setup" reasoning `--target=8086-dos`'s PSP-provided stack uses), and `jp 0` instead of a halt
  loop to exit - CP/M transfers control with a bare `jp`, not a `call`, so there's no return
  address on the stack to `ret` to; `$0000` is CP/M's own warm-boot vector, which reloads the
  CCP.

  The Kaypro II has no documented, fixed memory-mapped screen or keyboard address the way
  `z80-trs80`'s video RAM does - its 80x24 display is a Z-19-compatible serial terminal, reached
  only through CP/M's own BDOS console calls, not Kaypro-specific hardware. `src/rt/kaypro/`
  is accordingly a CP/M 2.2 BDOS runtime first and a Kaypro II one only incidentally: every one
  of its functions is a direct wrapper around one of the documented CP/M 2.2 BDOS calls (`call
  5`, function number in `C`, covering console and list-device I/O, the buffered line-input and
  direct-console-I/O calls, and the full file/disk-management call set - open/close/make/
  delete/rename/search, sequential and random read/write, DMA address, disk/user selection, and
  the login/read-only/allocation-vector and version queries), cross-checked against Digital
  Research's own CP/M 2.2 Interface Guide - the stable, documented ABI every real CP/M 2.2
  machine implements identically, unlike a BIOS call table. `examples/z80-kaypro/test.py` runs
  the "hello world" example on `z80-python` with a minimal BDOS stand-in of its own (just the two
  console-output functions that example reaches), intercepting `call 5` itself rather than
  patching in a bare `RET` the way `z80-msx`'s CI check does, since this test needs the call to
  actually do something, not just be reachable.
- **z80-sordm5** — a separate `--target` (same shape as `z80-coleco`/`z80-msx`/`z80-kaypro`):
  the Sord M5, a Z80/TMS9918/SN76489 Japanese home computer. Its monitor ROM maps a cartridge's
  ROM straight into a fixed window, `$2000`-`$6FFF` (up to 20 KiB), and jumps there on reset with
  no header or signature to check first - unlike `z80-coleco`'s BIOS-readable cartridge header or
  `z80-msx`'s `"AB"` signature - so `--format=raw` (the only format this target offers, like
  `z80-kaypro`; see `docs/using.md`'s own `--format` row) already writes exactly what a real
  cartridge's ROM holds. `SordM5LinkerFactory.cpp`'s `makeSordM5Linker()` links at `$2000`
  accordingly, and sets SP to `$8000` - one past the top of the M5's own 4K internal RAM
  (`$7000`-`$7FFF`), the only writable memory a plain cartridge has, unlike plain `z80`'s own
  entry stub, which assumes `$FF00` is itself ordinary RAM. Memory map and I/O port numbers come
  from MAME's own `src/mame/sord/m5.cpp` (its `m5_mem`/`m5_io` address maps); there is no
  Sord-published technical reference bundled with this project to cross-check them against.

  Every piece of hardware `src/rt/sordm5/` touches - the TMS9918 VDP (ports `$10`/`$11`, the same
  value-then-register|`$80` write and low-byte-then-high-byte address-set sequences
  `z80-coleco`'s/`z80` (sms/gg)'s own VDP primitives use), the SN76489 sound chip (`$20`, a
  single write port), and the seven-row keyboard matrix (`$30`-`$36`, one row per port, read
  through `IN A,(C)` since the port number is a runtime value, not a literal - see
  `sordm5_keyboard_row()`'s own header comment) - is port-mapped, reached the same
  "stage one byte through a global, `IN`/`OUT` immediately around it" way `coleco.c`'s own
  primitives are (see that file's own header comment for why a C expression can't name a port
  directly). Deliberately not covered, for the same "no byte-identical ROM/BIOS to verify
  against" reason `z80` (sms/gg)'s own entry above gives: any text/tile output (no Sord technical
  manual bundled here confirms what VDP mode/font, if any, the monitor leaves set up before
  jumping to `$2000`, unlike `z80-coleco`'s documented BIOS state), the Centronics printer port
  (`$40`) and the i8255 PPI (`$70`-`$73`) behind it, and the cassette interface (`$50`) - none of
  their handshake protocols are described in any source consulted. `tests/run_sordm5_rt_tests.sh`
  and `examples/z80-sordm5/test.py` both run against an independent Z80 core (`z80-python`) with
  a small synthetic VDP/sound/keyboard model standing in for the real chips, the same "no real
  hardware to test against" situation `z80` (sms/gg)'s own entry describes.
- **z80-mtx** — a separate `--target` (same shape as `z80-coleco`/`z80-msx`/`z80-kaypro`/
  `z80-sordm5`): the Memotech MTX (MTX500/MTX512), a Z80/TMS9929A/SN76489A British home computer.
  Every documented source agrees the bottom `$4000` of its address space is ROM - a monitor plus
  resident BASIC, bank-switched for extra ROM pages - with RAM starting at `$4000` on every
  configuration, the smallest being the MTX500's own 32KB (`$4000`-`$BFFF`); `MtxLinkerFactory.cpp`'s
  `makeMtxLinker()` links there accordingly, and sets SP to `$C000` - one past the top of that
  smallest config - so the same binary is safe on an MTX512 or RS128 too. `--format=raw` (the
  only format this target offers, like `z80-sordm5`/`z80-kaypro`; see `docs/using.md`'s own
  `--format` row) already writes exactly that flat image - there's no byte-exact native MTX
  tape/disk container documented in any source consulted. Port numbers come from the MEMU
  emulator's own source (`github.com/Memotech-Bill/MEMU`, `src/memu/memu.c`'s port dispatch and
  the `mem.c`/`vdp.c`/`snd.c`/`kbd2.c` handlers it calls); there is no Memotech-published
  technical reference bundled with this project to cross-check them against - the same situation
  `z80-sordm5`'s own entry above describes for the Sord M5.

  Every piece of hardware `src/rt/mtx/` touches - the TMS9929A/TMS9928A VDP (ports `$01`/`$02`,
  the same value-then-register|`$80` write and low-byte-then-high-byte address-set sequences
  `z80-sordm5`'s own VDP primitives use), the SN76489A sound chip (`$06`, a single write port),
  and the 8x10 keyboard matrix (a drive/row-select write port, `$05`, plus two sense read ports,
  `$05`/`$06`) - is port-mapped, reached the same "stage one byte through a global, `IN`/`OUT`
  immediately around it" way `coleco.c`'s own primitives are. Deliberately not covered, for the
  same "no byte-identical ROM/BIOS to verify against" reason `z80-sordm5`'s own entry gives: the
  cassette tape interface (`$03`) and the Centronics-style printer port (`$00`/`$04`) - neither
  one's handshake protocol is described in any source consulted - and the unimplemented PIO port
  (`$07`), which MEMU itself stubs out. `tests/run_mtx_rt_tests.sh` and `examples/z80-mtx/test.py`
  both run against an independent Z80 core (`z80-python`) with a small synthetic VDP/sound/
  keyboard model standing in for the real chips, the same "no real hardware to test against"
  situation `z80-sordm5`'s own entry describes.
- **z80-einstein** — a separate `--target` (same shape as `z80-coleco`/`z80-msx`/`z80-kaypro`/
  `z80-sordm5`): the Tatung Einstein TC-01, a Z80 British home computer. Like `z80-kaypro`, this
  one is a real OS ABI, not hardware: a program is a `.com` file loaded by Xtal DOS, the
  Einstein's own native disk operating system, at `$0100` (256) with no header at all -
  `--format=raw` (the only format this target offers; see `docs/using.md`'s own `--format` row)
  already writes exactly that. `Z80LinkerFactory.cpp`'s `makeZ80EinsteinLinker()` builds the
  entry object identically to `makeZ80KayproLinker()` - no stack setup, `jp 0` instead of a halt
  loop to exit - since both rest on the same CP/M 2.2 convention.

  The Einstein has its own real hardware - a TMS9129 VDP, an AY-3-8910 sound chip that also scans
  the keyboard matrix, and a 1770-family floppy disk controller among it - but every source
  consulted (Wikipedia, the cpcwiki/oldwiki Einstein pages, and the James Kingdom "tatung
  computers" page) names only the chips, with no port address, register layout, or interrupt
  wiring for any of them, and no Einstein emulator is available in this environment to derive or
  check a candidate port map against - the same "no byte-identical reference to verify against"
  situation `z80-sordm5`'s own entry above describes for several of its own ports. What every one
  of those sources agrees on instead is that the Einstein's native OS, Xtal DOS, is
  CP/M-compatible, so `src/rt/einstein/` is a CP/M 2.2 BDOS runtime first and an Einstein one only
  incidentally - the same shape as `src/rt/kaypro/`, covering the same documented CP/M 2.2 BDOS
  call set (console and list-device I/O, buffered line-input and direct-console-I/O, and the full
  file/disk-management set), cross-checked against Digital Research's own CP/M 2.2 Interface
  Guide rather than any Einstein-specific hardware. `examples/z80-einstein/test.py` runs the
  "hello world" example on `z80-python` with the same minimal BDOS stand-in `z80-kaypro`'s own
  test uses, intercepting `call 5` itself.
- **z80 (sms/gg)** — the Sega Master System and Game Gear need no
  separate `--target` (same "machine convention, not a new backend"
  shape as `zx spectrum`/`amstrad cpc` below): their cartridge ROM
  window starts at `$0000`, reached with `--base=0` (plain `z80`'s own
  default base, `$8000`, is for machines whose ROM/RAM instead starts
  higher up), and `--format=sms`/`--format=gg` write the real 16-byte
  "TMR SEGA" cartridge header (signature, a checksum, and a region/size
  byte - `$4`/`sms` vs. `$6`/`gg` for the region nibble) at whichever of
  the three offsets smspower.org's own ROM Header page documents
  (`$1ff0`/`$3ff0`/`$7ff0`, for an 8/16/32 KiB image) - see
  `src/fileformat/smsrom/SmsRomFormat.h`'s own header comment for why
  only those three sizes are supported (every larger size that page
  documents is itself flagged "unused"/"buggy"/"rarely used"). Both
  `src/rt/sms/` and `src/rt/gamegear/` reach their VDP/PSG/controller
  ports entirely through `IN`/`OUT` - the same port-mapped shape
  `src/rt/coleco/` uses, and (per nakardo's own SMS/GG port-map
  document) the identical port numbers for everything but the Game
  Gear's own dedicated Start-button port (`$00`). Neither runtime
  attempts text/tile output: a cartridge here boots straight into user
  code with no BIOS-supplied font or established VDP mode to rely on,
  unlike ColecoVision's own BIOS-preloaded one - see `src/rt/sms/sms.h`'s
  own header comment. Also not covered: the Pause button's NMI (this
  backend has no interrupt-vector/ISR support to hook one with) and PSG
  tone timing (the same cycle-exact-loop problem `atari2600`/`zx
  spectrum` describe).
- **zx spectrum** — like `z80-coleco`, the same `z80` backend under a
  different machine convention rather than a separate `--target`: the
  48K ZX Spectrum has a full, uncontended RAM window at `$4000`-`$FFFF`
  and no memory-map hazard to work around (unlike the Atari 2600's TIA
  or ColecoVision's 1KB RAM ceiling), so `--target=z80` already links at
  this platform's own base. The only new piece is `--format=sna` (see
  `docs/using.md`'s own `--format` row and
  `src/fileformat/sna/SnaFormat.h`): a real `.sna` snapshot, the de
  facto standard every Spectrum emulator (Fuse, ZEsarUX) loads directly
  with no tape-loading step - a 27-byte register header (with no PC
  field at all; every loader instead restores every other register,
  sets SP, then executes one bare `RET`, popping the entry address from
  a reserved cell this writer plants at `$FFFE`-`$FFFF` - the "bootstrap
  trick" every `.sna`-writing tool uses) followed by a 49152-byte dump
  of the whole 48K RAM window.
  Since a snapshot boots straight into user code and never runs the
  ROM's own reset sequence, `src/rt/zxspectrum/` only ever touches real
  hardware the ROM's own system variables have no part in: the ULA port
  (`$FE` - border color, speaker toggle, and the keyboard's 8 half-rows,
  each read via `IN A,(n)` with the half-row select byte preloaded into
  A, since a real Z80's `IN A,(n)`/`OUT (n),A` put that register on the
  address bus's upper byte), and the screen's own two memory-mapped regions: attribute memory
  (`$5800`-`$5AFF`, plain stores - no `asm{}` needed, like `z80-trs80`'s
  video RAM) and the pixel bitmap (`$4000`-`$57FF`, using the real,
  famously non-linear ZX Spectrum screen address formula, computed with
  plain shifts/masks rather than a lookup table). Deliberately not
  covered, each for a documented reason: the ROM's print routine
  (`RST $16`, needs real system-variable state this project doesn't
  fake), beeper tone/pitch generation and tape-signal decoding (both
  need a precisely cycle-timed loop, the same "racing the beam" problem
  `atari2600`/`2a03` describe), and the Kempston joystick (a common but
  genuinely optional third-party add-on, not built into every real 48K
  Spectrum).
- **amstrad cpc** — like `z80-coleco`/`zx spectrum`, the same `z80` backend
  under a different machine convention: the CPC's free RAM window
  (`$4000`-`$BFFF`, clear of the lower ROM below it and screen memory
  above it) comfortably contains plain `z80`'s own default link base,
  `$8000`, so no separate target or base-address change is needed. The
  only new piece is `--format=amsdos` (see `docs/using.md`'s own
  `--format` row and `src/fileformat/amsdos/AmsdosFormat.h`): the real
  128-byte header every CPC disk/tape binary carries, which AMSDOS's own
  `LOAD`/`RUN` and most emulators read to find a program's own load/
  entry address and length.
  `src/rt/cpc/` reaches real, documented CPC hardware directly, no
  firmware call: the Gate Array (port `$7F`) sets ink/border colors and
  the screen mode via two sequential `OUT`s each; the screen bitmap
  (`$C000`-`$FFFF`, ordinarily mapped RAM, plain stores like
  `zx spectrum`'s own screen memory) only supports mode 2 (640x200,
  monochrome) - modes 0/1 interleave each pixel's bits across a byte's
  high and low nibbles, genuinely trickier to get right than mode 2's
  flat 1-bit-per-pixel layout, with no CPC emulator in this project to
  cross-check a candidate decoding against; and `cpc_psg_write()`
  writes directly to the AY-3-8912 sound chip's registers through the
  8255 PPI's own well-documented register-write bus sequence (ports
  `$F4`/`$F6`), using `IN r,(C)`/`OUT (C),r` from `asm{}`. Reading the
  keyboard matrix (through the same PSG/PPI bus) is deliberately not
  implemented: the secondary sources consulted gave inconsistent detail
  on the exact bit sequence that selects a keyboard row rather than a
  PSG register, and there's no emulator here to verify a candidate
  sequence against.
  A real, previously-unknown hazard surfaced while building this:
  `Z80Codegen.cpp`'s hardware stack starts at a fixed `$FF00` shared by
  every z80 platform (see `docs/known-bugs.md`'s own entry), which
  collides with the very top of the CPC's own screen RAM - writing
  close enough to `$FF00` while any function is still on the call stack
  corrupts that call's own return address/locals instead of the
  intended byte. `cpc_cls()`/`cpc_set_pixel()` stay clear of it by
  leaving the screen bitmap's last 512 bytes (and the bottom ~48 of its
  200 scanlines) untouched - no other z80 platform here writes memory
  that close to `$FF00`, so none of them hit this.
- **zx81** — like the other z80 machine platforms above, plain `--target=z80`,
  no separate target. Unlike them, it gets no native `--format` at all:
  the ZX81's own tape/file format (".p") is, by every source consulted,
  a dump of a *saved BASIC program and its workspace*, resumed by
  re-entering BASIC's own continuation logic (recalculating `D_FILE`/
  `RAMTOP` after loading) - not a general, BASIC-independent CPU-state
  snapshot the way `zx spectrum`'s `.sna` is, and no source agreed
  closely enough on its exact header/field layout to implement with any
  real confidence. `--format=raw` is the only output this platform
  gets.
  `src/rt/zx81/` is correspondingly thin: the ZX81 has no border, no
  bitmap, no attribute memory, and no sound chip - its entire display
  is generated live by the ROM from a character-code "display file"
  during precisely-timed CPU windows (`SLOW` mode), with no pixel byte
  this runtime could poke directly the way `zx spectrum`'s/`amstrad
  cpc`'s own runtimes do. The only two primitives offered -
  `zx81_display_on()`/`zx81_display_off()` (port `$FE`/`$FD`, enabling/
  disabling the NMI generator that drives that display loop) and
  `zx81_key_row()` (port `$FE`, read with the row-select byte preloaded
  into `A`, the same hardware quirk `zx spectrum`'s own `zx_key_row()`
  uses) - carry a real confidence caveat the other z80 runtimes here
  don't: every source agreed on *what* those ports do, but also warned
  that keyboard reading from machine code is unreliable outside `SLOW`
  mode, with no official technical reference or ZX81 emulator available
  in this project to verify either claim against.
- **Heath/Zenith H89** — like the other z80 machine platforms above, plain
  `--target=z80`, no separate target, plus `src/rt/h89/`'s console runtime
  library (`h89.h`/`h89.c`): console I/O through the H89's onboard
  8250-compatible console UART at base port `$E8` (data register) / `$ED`
  (line status register) via `IN`/`OUT` - the same base address and
  register layout `--target=8080`'s own Heathkit H8 runtime above uses,
  since the H89 keeps the same console UART wiring its predecessor the H8
  does, and the ports the H89's own MTR-88/MTR-90 ROM monitor, HDOS and
  CP/M all use for the console (`TT:`) device. No native file/disk format
  either - a real H89 running HDOS or CP/M loads a flat binary at `$0100`
  (CP/M's TPA, and HDOS's own program load address too), the same
  `--format=raw --base='$100'` convention `8080-altair`'s own example
  uses for the Altair's CP/M-compatible TPA. Tested the same way as plain
  `z80` above, with `read_port`/`write_port` callbacks standing in for the
  console UART (`examples/z80-h89/test.py`), covering both the transmit
  path (`h89_putc()`/`h89_puts()`) and the receive path (`h89_getc()`).
  The H89's floppy controller, front-panel bank-select port (`$F2`) and
  other onboard hardware are also standard, but this runtime leaves them
  out: console I/O is the only piece this project found a solid,
  corroborated register map for (the port table, LSR bit layout, and
  cross-check against the already-implemented H8 console UART above).
- **z80-ace** — like the other z80 machine platforms above, plain `--target=z80`, no separate
  target, plus `src/rt/ace/`'s runtime library (`ace.h`/`ace.c`): the Jupiter Ace, a 1982 British
  Z80A home computer whose 8K ROM is a FORTH interpreter/compiler, not BASIC - this runtime never
  enters it, the same "flat binary, no firmware call" convention `z80-sol20`'s own entry above
  uses. Unlike the ZX81's own ROM-generated display with no CPU-writable framebuffer at all (see
  `zx81`'s own entry above), the Ace has a real memory-mapped character-cell screen: a 768-byte
  display file (`$2400`-`$26FF`, 32 columns by 24 rows, one byte per cell - bit 7 selects inverse
  video, bits 6-0 select a character) and a writable, 1K character generator (`$2C00`-`$2FFF`,
  128 characters, 8 bytes each) the ROM itself builds the initial font into but a program can
  freely redefine - genuinely unlike the Spectrum's/ZX81's own ROM-resident, read-only fonts.
  Assumes the 48K RAM expansion (RAM `$4000`-`$FFFF`), the same "assume the platform's maximum
  configuration" convention `zx spectrum`'s own entry above takes, since the unexpanded Ace's
  built-in 3K (`$2000`-`$3FFF`) sits below both `z80`'s own `$8000` link base and its `$FF00`
  hardware stack. A single I/O port, `$FE` (k1.spdns.de's own ROM `io.txt` transcription),
  carries three things at once: the keyboard matrix (the half-row select byte on the upper
  address bus, the same `IN A,(n)` quirk `zx81`'s/`zx spectrum`'s own entries above use, just with
  the Ace's own 8-half-row layout), the speaker (every `IN`/`OUT` on this port clicks it), and the
  cassette interface (bit 3 of an `OUT` drives MIC-OUT, bit 5 of an `IN` reports EAR-IN).
  `src/rt/ace/`'s own keyboard primitive is offered only as the undecoded raw half-row read, the
  same `zx81_key_row()`-style "no ASCII table" choice `zx81`'s own entry above explains and for
  the same reason: nothing consulted describes the ROM's own debounce/multi-key-rejection
  behavior precisely enough to reproduce here.

  Also supports `--format=ace` (see `docs/using.md`'s own `--format` row and
  `src/fileformat/ace/AceFormat.h`): the real Jupiter Ace cassette "bytes file" layout, a sequence
  of 2-byte-length-prefixed chunks - a 25-byte header block (file type, a 10-byte space-padded
  filename, 16-bit file length and start address, five unused 16-bit sysvar fields filled with
  spaces) plus its own XOR checksum, then the program's own bytes plus their own XOR checksum -
  the same two-chunk shape every Ace emulator's own `.tap` file uses (jupiter-ace.co.uk's own
  "Ace Tape Format"/"TAP file format" pages; the checksum rule - XOR over the type byte too,
  unlike the Spectrum's own convention of excluding its leading flag byte - comes from
  k1.spdns.de's own zxsp emulator source). No FORTH dictionary save is attempted (file type 0):
  this runtime never touches the interpreter's own live vocabulary/stack state, so there is
  nothing of that shape to serialize - every file this writer produces is a type-0xFF bytes file.

  There is no verified Jupiter Ace emulator wired into this project (see `docs/known-bugs.md`'s
  own entry) - MAME's own `ace` driver and the standalone Ace emulators found while researching
  this platform (xAce, SpudACE, EightyOne) have no confirmed scriptable/headless mode. Tested
  the same way as plain `z80` above, on `z80-python`: `tests/run_ace_rt_tests.sh` exercises every
  function in `ace.c` directly (video/character-set writes read back straight out of simulated
  memory, keyboard/speaker/tape through `read_port`/`write_port`), and
  `examples/z80-ace/test.py` decodes `--format=ace`'s own output itself (an independent,
  from-spec parser checking both chunks' own checksums) before running it.
- **6809** — real Motorola 6809 assembly/machine code (`M6809Assembler.h`),
  a bare flat binary loaded/entered at `$3000` (12288). Big-endian, unlike
  every other target documented so far on this page. Values live in the
  same fixed memory cells (`ac`/`_bc`/`cx`/`dx`/`ptr`) as `z80`/`8080`,
  but a Local/Param's frame address is one `LEAX <off>,U` (`U` copied
  from `S` once per call) instead of `z80`'s multi-instruction push/pop-
  `ix` dance, since this chip has real indexed addressing `z80`/`8080`
  don't. Real `N`/`V` flags on `SUBD`/`CMPD` mean signed `<`/`<=`/`>`/`>=`
  need no sign-bit-bias trick either (unlike `z80`/`8080`). The real
  hardware `MUL` instruction is used directly for an
  `unsigned char * unsigned char` multiply; every other `*` still falls
  back to a shift-and-add loop (no 16x16 hardware multiply exists), and
  `/`/`%` are still repeated subtraction - no hardware divide, same as
  `z80`/`8080`. `long`/`long long` `*`/`/`/`%` are unsupported, same
  reasoning as `z80`/`8080`. Also supports `--format=decb` (see
  `docs/using.md`'s own `--format` row), the real CoCo `LOADM`/`CLOADM`
  binary-file convention, and `src/rt/coco/` is a TRS-80 Color Computer
  runtime that writes straight to the VDG's text-mode video RAM - unlike
  `z80`'s TRS-80 runtime, the VDG's character ROM doesn't use plain
  ASCII, so `coco_putc()` masks each code to 6 bits (`c & 0x3F`);
  lowercase and codes above `$5F` aren't supported by this runtime as a
  deliberate scope limitation, not a bug. No automated emulator-based
  test exists yet for this target or its CoCo runtime - see
  `docs/known-bugs.md`.
- **6809-vectrex** — a separate `--target`, sharing `6809`'s own codegen
  and calling convention but a different `GenericLinker` entry object and
  base address ($0000, the address the cartridge is mapped at, instead of
  $3000): the entry's first bytes are the GCE Vectrex cartridge header
  the BIOS reads at $0000 before running anything else - a copyright
  string starting "g GCE" and ending `$80`, a music pointer, title
  size/position bytes, and a title string - all fixed boilerplate baked
  into the linker (no way for a C program to customize it, the same
  limitation `z80-coleco`'s own header has). Also supports
  `--format=vectrex` (see `docs/using.md`'s own `--format` row), the real
  cartridge ROM image (`src/fileformat/vectrex/VectrexFormat.h`), padded
  with `$FF` up to the nearest of the conventional 4/8/16/32 KiB
  non-bankswitched cartridge sizes.

  `src/rt/vectrex/` is a BIOS-call runtime, not a memory-mapped one - the
  Vectrex has no video RAM; the display is an analog vector CRT the BIOS
  drives through a DAC in real time - so every function is a thin inline-
  `asm` wrapper around one fixed BIOS subroutine address (`Wait_Recal`,
  `Reset0Ref`, `Intensity_5F`, `Moveto_d`, `Dot_d`, `Random`, and a
  best-effort button-read routine). No official GCE technical reference
  is bundled with this project to confirm those addresses/calling
  conventions byte-for-byte - same best-effort caveat as `src/rt/trs80/`'s
  own header comment, cross-checked against two independent community
  sources where noted in `vectrex.h`. Text printing, sound (the
  AY-3-8912 PSG), and low-level timed vector-list line drawing are out of
  scope for this runtime - see that header's own comment for why - so
  this runtime's only drawing primitive is a single dot. No verified
  Vectrex emulator exists in this project's CI, so this target's example
  is compile-only - see `docs/known-bugs.md`.
- **tms9900** — real TMS9900 assembly/machine code (`TMS9900Assembler.h`),
  a genuinely different architecture from every other target on this
  page: its 16 "registers" (`r0`-`r15`) aren't real CPU registers at
  all, just 16 RAM words addressed through a separate Workspace Pointer
  (`WP`, set once via `LWPI`) - see `TMS9900Codegen.h`'s own header
  comment for the full register convention this backend adopts. Full
  orthogonal addressing (register/indirect/indirect-autoincrement/
  symbolic/indexed) reaches a Local/Param's own frame slot in one
  instruction (`[r10+N]`/`[r10-N]`, the real Indexed mode) - no
  software-pointer-staging workaround the 6502 backend needs. `*`/`/`
  use the real hardware `MPY`/`DIV` (16x16→32 multiply, 32÷16→16r16
  divide); `DIV` is unsigned-only in hardware, so signed division
  negates both operands to magnitudes first and fixes the quotient/
  remainder's sign afterward - the chip has no signed divide at all.
  `<<`/`>>` use the real hardware `SLA`/`SRL`/`SRA`, whose count comes
  from an immediate or, when that field is 0, from `r0`'s own low
  nibble at runtime. Genuinely separate signed (`JLT`/`JLE`/`JGT`) and
  unsigned (`JL`/`JH`/`JHE`) branch conditions exist in hardware, unlike
  the 6502/z80's sign-bit-correction tricks - but the chip has no
  direct signed `>=` or unsigned `<=` jump at all, synthesized instead
  by swapping which operand `C` compares against which (see
  `TMS9900Codegen.cpp`'s own `genCompare()`/`emitCompare()` comments).
  There's also no plain bitwise AND instruction - only `SZC` ("set
  zeros corresponding", i.e. `dst &= ~src`) and `SOC` (`dst |= src`) -
  so `&` is synthesized as `dst &= ~(~src)` via `INV` plus `SZC`. The
  real documented subroutine-linkage convention is used directly: `BL`
  sets `r11` to the return address (no hardware call stack exists at
  all), and a nested call saves/restores `r11` around it, same as real
  TMS9900 software always has to. `long`/`long long` aren't implemented
  - every such code path throws a clear error rather than emitting
  wrong code, a deliberate scope cut (see `TMS9900Codegen.h`'s own
  header comment), not a bug. No pip-installable Python TMS9900 core
  exists, so this target has no automated execution test - see
  `docs/known-bugs.md` for exactly how it was verified anyway (a
  disposable from-scratch interpreter, not checked into this project,
  that caught two real bugs during development).
- **8008** — Intel's first microprocessor, the most primitive target
  here: no stack pointer or PUSH/POP (`CALL`/`RET` use a real but
  internal 7-level return stack — a hardware ceiling on call-nesting
  depth this backend can't extend), no 16-bit instructions, no
  direct-addressing load/store (every memory access goes through
  `H`,`L`), and rotates that only work on the accumulator. Saving one
  operand, and giving every Local/Param a per-call frame for recursion,
  both need a software stack this backend builds itself (a fixed RAM
  region plus its own frame-pointer/stack-pointer cells, locals at
  ascending addresses to avoid base-minus-index arithmetic). The
  in-process assembler, and so `asm { }`, covers the whole 8008
  instruction set (`I8008Assembler.h`) in both Intel's original MCS-8
  mnemonics (`lab`, `lmi 5`, `inb`, `adm`, `ndi`, `jfc`, `ctz`, `rfp`,
  `inp`, `out`, `rst`, `hlt`) and 8080-style ones (`mov a,b`, `mvi m,5`,
  `inr b`, `add m`, `ani`, `jnc`, `cz`, `rpo`, `in`, `call`), plus
  `mvilo`/`mvihi` for the low/high byte of an address and `nop` (`laa`).
  `tests/isa/i8008.txt` lists every accepted form with its bytes; the
  forms the chip doesn't have - `inr`/`dcr` of `a` or `m`, `mov m,m`
  (that byte is HLT), PUSH/POP and the 8080's register-pair, direct-
  address and flag instructions - an 8-bit immediate outside -128..255,
  a jump/call target past 0x3fff, an `inp` port outside 0-7 or an `out`
  port outside 8-31 are rejected with an error naming the C source line.
  The 8-entry return-address stack (7 nested calls) is a run-time limit
  the assembler can't check; a program and its globals must also end
  below 0x3c00, where the fixed RAM cells start, which `--format=raw`
  checks. No 8008 emulator is available as a package, so
  `tests/run_tests.sh --target=8008` runs a small from-scratch emulator
  written for this, standard library only, that models the 8-entry
  return stack exactly (the shared tests that recurse deeper than 7
  calls are skipped on this target). `make test` runs
  `i8008_assembler_test` (the whole manifest plus every one of the 256
  opcode bytes), `tests/run_i8008_asm_tests.sh` (`tests/i8008/asm/*.c`
  byte checks and `tests/i8008/asm_errors/*.c` rejections) and
  `tests/i8008_link_test.py` (separate compilation, run on that
  emulator); instructions the code generator never emits (`rst`, `inp`/
  `out`, conditional returns, `hlt`) are verified by encoding only.
- **8051**/**8052**/**8031**/**8032** — real MCS-51 machine code from an in-process assembler
  for the complete Intel instruction set in Intel syntax (`MCS51Assembler.h`): every addressing
  mode of all 111 instructions, i.e. all 255 defined opcodes (0xA5, the one undefined opcode, is
  reachable only as data), `MOV A,ACC` rejected as Intel documents it invalid, bit operands as
  bit names, raw bit addresses or `byte.n` on a bit-addressable byte, the 8051/8052 SFR and bit
  names, and AJMP/ACALL's 2K-page rule (checked at assembly time, or by the linker through an
  11-bit relocation in separately compiled code). `asm { }` blocks go through the same
  assembler, with errors reported against the C source line. One shared backend for all four
  part numbers (provably byte-identical output across them). A genuinely Harvard target: CODE
  and external DATA (`XDATA`, via `MOVX`+`DPTR`) are separate address spaces, so every variable
  lives in XDATA, while the fixed scratch pseudo-registers live in internal RAM 0x30-0x3F and the
  hardware stack starts above them at 0x40 (64 bytes on an 8051/8031, 192 on an 8052/8032 -
  roughly 10 or 30 levels of recursion). `int` is 16 bits; `long`/`long long` arithmetic is
  rejected at compile time. No hardware 16-bit multiply/divide (`MUL AB`/`DIV AB` are
  8x8→16/8÷8 only, `MUL AB` used for an unsigned char product), so `*`/`/`/`%` are software
  loops (16-step shift-and-add, shift-and-subtract); comparisons use the same N-xor-V idiom as
  6502/8080. Separately compiled objects each get an `__init` routine for their own globals,
  which the linker's entry object calls before `main`. `tests/isa/mcs51.txt` lists every form
  with its encoding (cross-checked against sdcc's `sdas8051`), checked by
  `tests/mcs51_assembler_test.cpp` together with the whole 256-opcode space;
  `tests/run_mcs51_asm_tests.sh` checks `tests/mcs51/asm/*.c` byte by byte, the
  `tests/mcs51/asm_errors/*.c` rejections, and runs `tests/mcs51/exec/*.c` on ucsim's `s51`
  simulator (part of sdcc), which `tests/run_tests.sh --target=8051` and
  `tests/mcs51_link_test.py` (separate compilation) also use.
- **pic16** — real PIC16 mid-range (14-bit core) code for the classic PIC16F84A: its SFR map
  (`INDF`=0, `STATUS`=3, `FSR`=4, `INTCON`=0x0B), 68-byte GPR bank (0x0C-0x4F, bank 0; bank 1
  only through `STATUS<RP0>`), 1K words of program memory (0x000-0x3FF, well inside the 11-bit
  `GOTO`/`CALL` range, so `PCLATH` paging is never needed), and 8-level hardware call stack — a
  return-address-only stack that bounds call nesting, recursion included. `int` is 16 bits and
  lives in two-byte pseudo-registers (`ac`, `bc`, `cx`, `dx`); `long`/`long long`/floating point
  are rejected at compile time. There's no hardware multiply or divide: `*` is shift-and-add and
  `/`/`%` are shift-and-subtract long division, truncating toward zero for signed operands;
  comparisons, division and `>>` are unsigned when an operand is `unsigned int`, and `>>` of a
  signed value is arithmetic. Every Local/Param gets a per-call frame on a 32-byte software stack
  (`SSTACK`, reached through `FSR`/`INDF`), which nothing checks for overflow. Genuinely Harvard:
  program memory (14-bit words) and data memory (byte-addressed file registers) are separate
  spaces with independent cursors (`org` for code, a private `orgram` for data). A whole program
  (`--format=hex`, Intel HEX with no configuration word) or a linked one is rejected when its code
  exceeds 1024 words or its globals run past 0x4F. Under separate compilation each object that
  defines globals gets an init routine, which the linker's entry sequence calls before `main`.
  `main`'s return value is left in `ac` (file registers 0x0C/0x0D) when the program reaches its
  final `HALT: goto HALT` loop. Taking a function's address works, including across separate
  compilation for an extern function; calling through it is rejected (`CALL`/`GOTO` take only a
  literal address, and rcc doesn't generate the core's computed jump through `PCLATH`/`PCL`).

  The assembler covers the whole mid-range instruction set: all 35 instructions of the PIC16F84A
  data sheet (byte-oriented `f,d` with `d` as `w`/`f` or `0`/`1`, bit-oriented `f,b`, literal and
  control, including `CLRWDT`, `SLEEP` and `RETFIE`) plus the PIC16C5X-compatibility `OPTION` and
  `TRIS 5-7` the Mid-Range Reference Manual still defines. Enhanced mid-range (PIC16F1xxx) and
  PIC18 instructions are rejected by name, as are out-of-range operands (a 7-bit file address, bit
  0-7, a byte literal from -128 to 255, an 11-bit `GOTO`/`CALL` target), and an error inside an
  `asm { }` block names its C source line and the statement. `tests/isa/pic16.txt` lists every form
  with its encoding (taken from DS31029A/DS35007 and cross-assembled with gpasm), checked by
  `tests/pic16_assembler_test.cpp` together with every encodable word of every instruction;
  `tests/run_pic16_asm_tests.sh` checks `tests/pic16/asm/*.c` word by word and runs each on gpsim's
  PIC16F84 model, checks the `tests/pic16/asm_errors/*.c` rejections, and runs `tests/pic16/*.c`
  on gpsim. `tests/run_tests.sh --target=pic16` runs the shared corpus (plus `tests/pic16/*.c`)
  through `tests/pic16_sim.py`, which turns the watchdog timer off with a configuration word
  before simulating, and `tests/pic16_link_test.py` covers separate compilation and the memory
  limits.
- **pic18** — real PIC18 code for the PIC18F2420: 16 KB of program memory (8192 16-bit words,
  well inside the 20-bit `GOTO`/`CALL` range, so no paging), 768 bytes of data RAM of which rcc
  allocates only the 128-byte Access RAM (0x00-0x7F, so no `BSR` bank switching), the SFRs at
  0xF80-0xFFF reached through Access Bank offsets 0x80-0xFF, and a 31-level hardware return stack.
  The extended instruction set is off (`XINST` = 0, the erased configuration). `int` is 16 bits
  and lives in two-byte pseudo-registers (`ac`, `bc`, `cx`, `dx`); `long`/`long long`/floating
  point are rejected at compile time. `*` uses `MULWF` when both operands are `unsigned char` and
  shift-and-add otherwise; `/`/`%` are shift-and-subtract long division, truncating toward zero for
  signed operands; comparisons (`STATUS<C>` unsigned, `N` xor `OV` signed), division and `>>` are
  unsigned when an operand is `unsigned int`, and `>>` of a signed value is arithmetic. Locals and
  parameters live in per-call frames on a 48-byte software stack (`FSTACK`, reached through
  `FSR0`), so recursion works up to that stack's size or the hardware stack's depth, whichever
  runs out first; nothing checks either for overflow. Calling through a function pointer works:
  `PUSH` reserves a return-stack slot, `TOSU`/`TOSH`/`TOSL` get the return point, and writing `PCL`
  (after `PCLATU`/`PCLATH`) jumps to the callee. A whole program (`--format=hex`, Intel HEX with no
  configuration words) or a linked one is rejected when its code exceeds 8192 words or its data
  runs past 0x7F. Under separate compilation each object that defines globals gets an init
  routine, which the linker's entry sequence calls before `main`, and taking a function's address
  works whether it's defined in the same object or another. `main`'s return value is left in `ac`
  (file registers 0x00/0x01) when the program reaches its final `HALT: goto HALT` loop.

  The assembler covers the whole standard instruction set: all 75 instructions of DS39500A
  Table 31-1 (byte-oriented `f,d,a` and `f,a`, bit-oriented `f,b,a`, `MOVFF`, literal, control
  including `CALL`/`RETURN`/`RETFIE` with `FAST`, `PUSH`/`POP`, `RESET`, `SLEEP`, `CLRWDT`, `DAW`,
  the relative branches, `LFSR`, `MOVLB`, and `TBLRD`/`TBLWT` in all four table-pointer modes,
  written `tblrd*+`). `d` is `w`/`f` or 0/1 and `a` is `access`/`banked` or 0/1; an address up to
  0xFF or from 0xF80 defaults to the Access Bank and any other 12-bit address to `a` = 1. Code
  addresses (labels, `org`, branch and `GOTO`/`CALL` targets) are word addresses. The extended
  instruction set (`ADDFSR`, `CALLW`, `PUSHL`, ...) and PIC16-only instructions are rejected by
  name, as are out-of-range operands (a 12-bit file address, bit 0-7, a byte literal from -128 to
  255, `MOVLB` 0-15, `LFSR` 0-2, the 8- and 11-bit branch ranges, the 20-bit `GOTO`/`CALL` target)
  and `MOVFF` into `PCL`/`TOS*`; an error inside an `asm { }` block names its C source line and the
  statement. `tests/isa/pic18.txt` lists every form with its encoding (taken from DS39500A and
  cross-assembled with gpasm), checked by `tests/pic18_assembler_test.cpp` together with every
  encodable word of every one-word instruction; `tests/run_pic18_asm_tests.sh` checks
  `tests/pic18/asm/*.c` word by word and runs each on gpsim's PIC18F2420 model (all 75
  instructions execute there), checks the `tests/pic18/asm_errors/*.c` rejections, and runs
  `tests/pic18/*.c` on gpsim. `tests/run_tests.sh --target=pic18` runs the shared corpus (plus
  `tests/pic18/*.c`) through `tests/pic18_sim.py`, which turns the watchdog timer off with a
  configuration word before simulating, and `tests/pic18_link_test.py` covers separate
  compilation and the memory limits.
- **stm32** — real Thumb-2 assembly (ARMv7-M UAL) for a real STM32F100RB
  (Cortex-M3), the part on qemu's `stm32vldiscovery` board. Flash and RAM
  are genuinely separate address ranges (flash at 0x08000000 is read-only,
  8KB of SRAM at 0x20000000), so unlike the flat backends every global
  lives in RAM, reserved with `ram n` after `ramorg`, while code lives in
  flash behind a real two-word Cortex-M reset vector table (initial sp at
  the top of SRAM, reset handler with its Thumb bit set); `--format=raw` is
  exactly what `qemu-system-arm -M stm32vldiscovery -kernel` boots. The
  reset handler zeroes all of SRAM (its power-on content is undefined),
  copies every nonzero global initializer into place, calls `main`, and
  halts in a self-branch with `main`'s result in r0. `int`/`long` are 32
  bits and `long long` 64 (in r0:r1); `*` is `muls`, `/`/`%` are hardware
  `sdiv`/`udiv` (truncating toward zero), shifts and comparisons are signed
  or unsigned by operand type, and `long long` multiply, divide and
  variable shifts are software loops. Each function has a frame pointer
  (r7) and reserves its locals with `sub sp`; calls use `bl`/`push lr`/
  `pop pc`, arguments are pushed by the caller and released with `add sp`.

  Under separate compilation (`--format=coff`/`elf`/`aout`/... then
  `--link`) each object's flash code is relocated against its flash base
  and each object's RAM against its own RAM base: the linker lays the
  objects' RAM out one after another from 0x20000000 (each rounded to a
  word), rejects a link whose globals exceed the 8KB SRAM, and its entry
  sequence clears SRAM and calls every object's global-initializer routine
  (`fn___rcc_init_<first global>`) before `main`.

  The assembler is the ARMv7-M assembler of `cortex-m3` (`src/codegen/armm/
  ArmMAssembler.cpp`, used through `STM32Assembler.cpp` with the flash/RAM
  split switched on), so `asm { }` (guarded by `__STM32__`) accepts exactly
  the instruction set and UAL spelling described for `cortex-m3` below:
  every 16- and 32-bit ARMv7-M encoding including hardware divide, the
  exclusive and table-branch instructions, IT blocks, the M-profile
  `mrs`/`msr` special registers, `cps`, barriers, hints and the generic
  coprocessor instructions (which assemble, but fault on a Cortex-M3,
  which has no coprocessors). The ARMv7E-M DSP extension, floating point
  and A/R-profile or ARM-state instructions are rejected with an error
  naming the C source line, as are out-of-range operands, instructions or
  flash data placed after `ramorg`, and branches to a RAM address. Flash
  data is `dw`/`dh`/`db`. `tests/isa/stm32.txt` lists every accepted form
  with its halfwords, generated by `llvm-mc -triple=thumbv7m
  -mcpu=cortex-m3`, plus the reserved and out-of-profile forms;
  `tests/stm32_assembler_test.cpp` checks every entry and the flash/RAM
  object relocations. `tests/run_stm32_asm_tests.sh` (run by `make test`)
  checks `tests/stm32/asm/*.c` (each manifest group through an `asm { }`
  block, compared against the linked `--format=raw` bytes), the
  `tests/stm32/asm_errors/*.c` rejections, and runs separately compiled
  programs (globals across objects, odd-sized globals, offsets into
  another object's array, RAM overflow) and programs started with SRAM
  pre-filled with garbage under qemu. `tests/stm32/asm_exec_*.c` execute
  every instruction group except the ones that trap or stop the core
  (`svc`, `bkpt`, `udf`, `wfi`, the coprocessor instructions) on the
  board as part of `tests/run_tests.sh --target=stm32`; those are verified
  by encoding only.
- **i386** — real 32-bit protected-mode i386 assembly: `src/codegen/x86_8086`'s
  `8086` backend grown up one generation — the same register-centric
  model (`eax` the "ac", `ebx` the "other operand" and indirect-addressing
  register), the same real `imul`/`idiv`, `cmp`+conditional-jump, and
  `[label]`/`[ebx]`/`[label+ebx]` addressing, just 32 bits wide with a
  flat 4GB address space. Getting from power-on into protected mode is
  deliberately not this backend's job: `--format=raw`'s output is a real
  Multiboot image (the standard contract a bootloader like GRUB uses) —
  loading it via `qemu-system-i386 -kernel <file>` does the whole
  real-mode-to-protected-mode transition before this program's first
  instruction runs (confirmed against a real boot, reading `EAX`/`CS`
  over the monitor). The one thing this backend's own entry sequence
  still does is mask both real 8259 PICs (so `_ion()` never risks a
  triple fault) and run `fninit` (so the x87 FPU starts from its
  documented reset state) before calling `main`. This is also the only
  target with real **hosted** (real-OS) execution support — see
  `docs/using.md`'s `--target=i386-linux`/`i386-windows` and
  `docs/hosted-linux.md`.

  `float`/`double` use real x87 hardware floating point (`src/codegen/
  i386/I386Codegen.cpp`'s `genFloatExpr()`): every float/double op leaves
  its result on the FPU register stack (ST0), the same role `eax` plays
  for `int`, and a binary op's other operand always spills through a
  freshly-allocated memory scratch cell rather than a second FPU
  register — this dialect has no register-to-register x87 encodings at
  all. A float/double array is supported for a literal initializer, but
  compound assignment through a float/double array element or pointer
  (`arr[i] += x`, `*p += x`) is not implemented yet.
- **i486** — `i386`'s own backend (`src/codegen/i486/I486Codegen.cpp`
  inherits `I386Codegen` and overrides nothing about code generation
  itself, since every i486 is already i386-instruction-set compatible),
  plus the six instructions new at the 486 that `I386Codegen.cpp` never
  emits on its own but an `asm { }` block may: `bswap` (byte-swap a
  32-bit register), `xadd`/`cmpxchg` (read-modify-write register or
  `[label]` memory forms), and the privileged `invd`/`wbinvd`/`invlpg`.
  `--target=i386` still rejects all six (`src/codegen/i386/
  I386Assembler.cpp`'s `assembleI486()` is a separate entry point from
  `assembleI386()`, gated behind an `allowI486` flag the plain i386 path
  never sets), so a program built for `i386` that uses one fails to
  assemble exactly as a real 386 chip would reject the opcode. Formats,
  linker, and `--list-platforms` entries (`i486-raw`, `i486-coff`, etc.)
  are otherwise identical to `i386`'s own (see that entry above); `i486`
  has no hosted-OS triple (`i486-linux`/`i486-windows` don't exist — use
  `i386-linux`/`i386-windows`, since the ABI makes no 486-specific use
  of this).
- **i586** — `i386`'s own backend again (`src/codegen/i586/I586Codegen.cpp`
  inherits `I386Codegen` and, like `i486`, overrides nothing about code
  generation itself, since every i586/Pentium is already i386-instruction-set
  compatible), plus the five instructions new at the Pentium that
  `I386Codegen.cpp` never emits on its own but an `asm { }` block may:
  `cpuid`, `rdtsc`, the privileged `rdmsr`/`wrmsr`, and `cmpxchg8b` (an 8-byte
  compare-exchange against a `[label]` memory operand — no register form
  exists for it on real hardware). `i586` also still accepts every i486-only
  instruction (`bswap`/`xadd`/`cmpxchg`/`invd`/`wbinvd`/`invlpg`), since a
  real Pentium is i486-compatible too; `--target=i386`/`--target=i486` both
  still reject all five Pentium-only mnemonics (`src/codegen/i386/
  I386Assembler.cpp`'s `assembleI586()` is a separate entry point, gated
  behind an `allowI586` flag neither of the other two paths sets), so a
  program built for `i386`/`i486` that uses one fails to assemble exactly as
  a real 386/486 chip would reject the opcode. Formats, linker, and
  `--list-platforms` entries (`i586-raw`, `i586-coff`, etc.) are otherwise
  identical to `i386`'s own (see that entry above); `i586` has no hosted-OS
  triple either, for the same reason `i486` doesn't.

  Execution of `cpuid` and `rdtsc` is verified under `qemu-system-i386`
  (`tests/i586/cpuid.c` checks `cpuid`'s real EDX feature-flag output;
  `tests/i586/rdtsc.c` checks two back-to-back `rdtsc` reads never go
  backwards). `rdmsr`/`wrmsr`/`cmpxchg8b` are encoding-verified only
  (`tests/i586_assembler_test.cpp`, byte-exact against the Pentium's own
  opcode tables) — `rdmsr`/`wrmsr` need a real, implemented MSR to execute
  without faulting and `cmpxchg8b` needs a known-good memory operand shape,
  neither of which this backend's own generated code ever sets up, so there's
  no safe whole-program execution test for those three the way `cpuid`/`rdtsc`
  get.
- **armv7a** — real ARMv7-A A32 (32-bit ARM, not Thumb) assembly for an
  A-profile core such as the Cortex-A15: `r0`-`r12`, real `sp`/`lr`, a
  real hardware signed divide (`sdiv`, an optional ARMv7-A extension
  present on the qemu `cortex-a15` model this is tested against) plus
  `mls` for the remainder, and ARM's per-instruction condition field
  turning every comparison into one `cmp` + one conditionally-executed
  `mov` (`moveq`/`movlt`/etc.) with no branch at all. Tested against
  `qemu-system-arm -M none -cpu cortex-a15`. The in-process assembler, and
  so `asm { }` (guarded by `__ARMV7A__`), covers the full ARMv7-A A32
  instruction set of that core, with every condition code and the UAL
  `s`-then-condition suffix order (`addseq`): every data-processing
  instruction with every operand2 form (rotated 8-bit immediate, register,
  immediate shift `lsl`/`lsr`/`asr`/`ror`/`rrx`, register-shifted
  register), the `lsl`/`lsr`/`asr`/`ror`/`rrx` aliases, `adr`, `movw`/
  `movt` (and `mov` falling back to `movw` for a 16-bit constant), the
  multiply, long-multiply, halfword-multiply, saturating, media-multiply
  and `sdiv`/`udiv` groups, parallel add/subtract, pack/saturate/extend/
  reverse/bitfield instructions, `clz`, `mrs`/`msr` (including field
  masks, immediates and banked registers), hints, `b`/`bl`/`blx`/`bx`/
  `bxj`, every `ldr`/`str` byte/word/halfword/signed/doubleword and
  unprivileged form with immediate, register and scaled-register offsets
  in offset, pre-indexed and post-indexed modes plus PC-relative labels,
  `pld`/`pldw`/`pli`, `ldm`/`stm` in all four modes with every stack
  alias, writeback, user-register and exception-return forms, `push`/
  `pop`, `swp`/`swpb`, the exclusive family and `clrex`, `dmb`/`dsb`/
  `isb`, `svc`/`bkpt`/`udf`/`smc`/`hvc`/`eret`, `cps`, `setend`, `srs`/
  `rfe`, and the generic coprocessor instructions (`cdp`/`mcr`/`mrc`/
  `mcrr`/`mrrc`/`ldc`/`stc` and their `2` and long forms). VFP/Advanced
  SIMD aren't modeled, so coprocessors `p10`/`p11` are rejected; Thumb-only
  and ARMv8 AArch32 instructions are unknown mnemonics. The syntax is UAL
  respelled to fit the shared grammar - no `#`, `[rn-imm]`/`[rn+rm lsl 2]`
  for offsets, `wb` for `!`, register lists without braces and `user` for
  `^` (`ArmAssembler.h` has the full table). `tests/isa/arm.txt` lists
  every accepted form with its instruction word (each generated by
  `llvm-mc` and checked against GNU `objdump -m arm`) plus the reserved
  encodings, which are rejected with an error naming the C source line.
  `tests/arm_assembler_test.cpp` (every manifest entry) and
  `tests/run_arm_asm_tests.sh` (`tests/arm/asm/`, each instruction group
  through an `asm { }` block checked against the linked `--format=raw`
  bytes, and `tests/arm/asm_errors/`, rejected instructions) run under
  `make test`; `tests/armv7a/asm_*.c` run `asm { }` blocks that read and
  write C globals under qemu as part of `tests/run_tests.sh
  --target=armv7a`. Privileged, coprocessor and exception instructions
  are verified by encoding only, not executed.
- **armv8a** — real ARMv8-A A64 (64-bit AArch64) assembly for an
  A-profile core such as the Cortex-A53: the 32-bit `int` lives in
  `w0`-`w30` while addresses use the 64-bit `x0`-`x30`/`sp`/`x30`-as-`lr`
  view, relying on AArch64's architectural guarantee that every 32-bit op
  zero-extends into its 64-bit register (no explicit extension anywhere).
  Real `sdiv`+`msub` for `/`/`%`, real `cmp`+`cset` for comparisons,
  and `cbz`/`cbnz` drive `if`/`while` directly with no flags needed.
  Tested against `qemu-system-aarch64 -M virt -cpu cortex-a53`. The only
  other target with real hosted execution support — see
  `docs/using.md`'s `--target=armv8a-macos`. The in-process assembler, and
  so `asm { }` (guarded by `__aarch64__` or `__ARMV8A__`), covers the
  ARMv8.0-A A64 integer instruction set of that core: `add`/`adds`/`sub`/
  `subs` with 12-bit (optionally `lsl 12`) immediates, shifted-register
  and extended-register (`uxtb`-`sxtx`) forms, `cmp`/`cmn`/`neg`/`negs`,
  `adc`/`sbc` and `ngc`, `and`/`orr`/`eor`/`ands`/`tst` with bitmask
  immediates and every `lsl`/`lsr`/`asr`/`ror` shifted-register form, `bic`/
  `orn`/`eon`/`bics`/`mvn`, `movz`/`movn`/`movk` with every `lsl` amount and
  `mov` (register, to/from `sp`, wide or inverted-wide immediate, bitmask
  immediate), `sbfm`/`bfm`/`ubfm` and every alias (`sbfx`/`ubfx`/`bfxil`/
  `sbfiz`/`ubfiz`/`bfi`, `sxtb`/`sxth`/`sxtw`/`uxtb`/`uxth`, immediate
  `lsl`/`lsr`/`asr`), `extr`/`ror`, the variable shifts, `rbit`/`rev16`/
  `rev`/`rev32`/`clz`/`cls`, `udiv`/`sdiv`, the Cortex-A53's `crc32`/
  `crc32c`, `madd`/`msub`/`mul`/`mneg` and the long and high multiplies,
  `csel`/`csinc`/`csinv`/`csneg` with `cset`/`csetm`/`cinc`/`cinv`/`cneg`,
  `ccmp`/`ccmn`, `adr`/`adrp`, `b`/`bl`/`b.<cond>` (all 16 conditions plus
  `hs`/`lo`), `cbz`/`cbnz`/`tbz`/`tbnz`, `br`/`blr`/`ret`/`eret`/`drps`,
  `svc`/`hvc`/`smc`/`brk`/`hlt`/`dcps1`-`3`/`udf`, the hints, `clrex`/`dsb`/
  `dmb`/`isb`, `mrs`/`msr` (named system registers, the generic
  `s<op0>_<op1>_c<n>_c<m>_<op2>` spelling and the `spsel`/`daifset`/
  `daifclr` immediates), `sys`/`sysl` with the `ic`/`dc`/`at`/`tlbi`
  aliases, every `ldr`/`str` size and sign-extension with scaled unsigned,
  unscaled (`ldur`/`stur`), unprivileged (`ldtr`/`sttr`), pre-indexed,
  post-indexed, register-offset (`lsl`/`uxtw`/`sxtw`/`sxtx`) and literal
  addressing, `prfm`/`prfum`, `ldp`/`stp`/`ldpsw`/`ldnp`/`stnp`, the
  exclusive family (`ldxr`/`stxr`/`ldaxr`/`stlxr`, byte, halfword and pair
  forms) and `ldar`/`stlr`. Floating point and Advanced SIMD are rejected
  (the code generator has no floating-point support), as are the ARMv8.1
  LSE atomics and later extensions. The syntax is A64 respelled to fit the
  shared grammar - no `#`, `[xn-imm]`/`[xn+xm lsl 3]` for offsets and `wb`
  for `!` (`Arm64Assembler.h` has the full table). `tests/isa/arm64.txt`
  lists every accepted form with its instruction word (each generated by
  `llvm-mc` and checked against Apple's arm64 `as`) plus the reserved,
  unallocated and unpredictable encodings, which are rejected with an error
  naming the C source line. `tests/arm64_assembler_test.cpp` (every
  manifest entry) and `tests/run_arm64_asm_tests.sh` (`tests/arm64/asm/`,
  each instruction group through an `asm { }` block checked against the
  linked `--format=raw` bytes, and `tests/arm64/asm_errors/`, rejected
  instructions) run under `make test`; `tests/armv8a/asm_*.c` run `asm { }`
  blocks that read and write C globals, branch, and use the exclusive and
  acquire/release instructions under qemu as part of `tests/run_tests.sh
  --target=armv8a`. Privileged, system-register, debug and exception
  instructions are verified by encoding only, not executed.
- **cortex-m3**/**cortex-m4**/**cortex-m7** — real ARM Thumb/Thumb-2
  assembly for the ARMv7-M "mainline" M-profile architecture (Cortex-M3
  class), one shared backend for all three part numbers. The code
  generator emits only ARMv7-M instructions, so its output runs unchanged
  on any ARMv7-M or ARMv7E-M core; baseline M-profile (Cortex-M0/M0+/M23,
  ARMv6-M) isn't covered. A real register machine with a hardware stack and
  hardware multiply — `generate()` returns a complete program loaded at a
  fixed address, no vector table (the simulator sets PC directly, unlike
  `stm32`/`mc68328`'s real-vector-table choice). Tested against
  `qemu-system-arm -M mps2-an385` by `tests/run_tests.sh
  --target=cortex-m3` (not run by `make test`). The in-process assembler,
  and so `asm { }` (guarded by `__CORTEX_M3__`, which `cortex-m4`/`m7`
  also define), covers the full ARMv7-M instruction set, 16-bit and 32-bit
  encodings: every data-processing instruction with modified-immediate,
  plain 12-bit (`addw`/`subw`), register and immediate-shifted register
  operands, the `lsl`/`lsr`/`asr`/`ror`/`rrx` shifts by immediate and by
  register, `neg`, `adr`, `movw`/`movt` (and `mov` falling back to `movw`
  for a 16-bit constant), `mul`/`mla`/`mls`, `smull`/`umull`/`smlal`/
  `umlal`, hardware `sdiv`/`udiv`, `ssat`/`usat`, `sbfx`/`ubfx`/`bfi`/`bfc`,
  `sxtb`/`sxth`/`uxtb`/`uxth` with rotation, `rev`/`rev16`/`revsh`/`rbit`/
  `clz`, every `ldr`/`str` byte/halfword/word/signed form with immediate
  (16-bit scaled, sp-relative, 12-bit, negative 8-bit), register and
  `lsl 0..3` scaled-register offsets in offset, pre-indexed and
  post-indexed modes plus PC-relative literals, the unprivileged
  `ldrt`/`strt` family, `pld`/`pli`, `ldrd`/`strd`, `ldm`/`stm`/`ldmdb`/
  `stmdb` with their stack aliases and `push`/`pop`, `ldrex`/`strex` (word,
  byte, halfword) and `clrex`, `tbb`/`tbh`, `b`/`bl`/`bx`/`blx` and
  conditional `b` with every condition, `cbz`/`cbnz`, `it` with every
  then/else pattern, the hints, `dbg`, `dmb`/`dsb`/`isb`, `svc`/`bkpt`/`udf`,
  `cpsie`/`cpsid`, `mrs`/`msr` on every M-profile special register (`apsr`
  and its `i`/`e`/`x` views, `ipsr`, `epsr`, `msp`, `psp`, `primask`,
  `basepri`, `basepri_max`, `faultmask`, `control`), and the generic
  coprocessor instructions (`cdp`/`mcr`/`mrc`/`mcrr`/`mrrc`/`ldc`/`stc` and
  their `2` and long forms). The ARMv7E-M DSP extension (the
  `cortex-m4`/`m7` hardware's SIMD, saturating and halfword multiplies,
  `apsr_g`), the floating-point extension (every `v*` mnemonic and
  coprocessors `p10`/`p11`) and A/R-profile or ARM-state instructions
  (`setend`, `ldrexd`, `blx label`, `cps` with a mode, ...) are rejected
  with an error naming the missing extension. The syntax is UAL respelled to
  fit the shared grammar - no `#`, `[rn-imm]`/`[rn+rm lsl 2]` for offsets,
  `wb` for `!`, register lists without braces (`ArmMAssembler.h` has the
  full table). Without a `.w`/`.n` qualifier the 16-bit encoding is used
  whenever the operands allow it, following UAL's rule that a 16-bit
  data-processing instruction sets the flags outside an IT block and not
  inside one; every instruction inside an IT block carries the block's
  condition, and branches, `cbz`, `adr` and literal loads start 16-bit and
  widen when their target is out of range. `tests/isa/armm.txt` lists every
  accepted form with its halfwords (each generated by `llvm-mc
  -triple=thumbv7m`) plus the reserved, UNPREDICTABLE and out-of-profile
  forms, which are rejected with an error naming the C source line.
  `tests/armm_assembler_test.cpp` (every manifest entry) and
  `tests/run_armm_asm_tests.sh` (`tests/armm/asm/`, each instruction group
  through an `asm { }` block checked against the linked `--format=raw`
  bytes; `tests/armm/asm_errors/`, rejected instructions; and a
  two-object `--link` whose image runs under qemu when available) run under
  `make test`; `tests/cortex-m3/asm_*.c` run `asm { }` blocks that read and
  write C globals, divide, use IT blocks, `cbz`, `tbb`, literals, register
  lists and the exclusive instructions under qemu as part of
  `tests/run_tests.sh --target=cortex-m3`. Privileged, coprocessor and
  exception instructions are verified by encoding only, not executed.
- **r10000**/**r4000** — MIPS assembly (`MipsAssembler.h`), big-endian, 32-bit.
  `--target=r4000` is a software-identical alias: the code generator emits only
  MIPS I instructions, which every MIPS I–IV and MIPS32 core runs. It uses
  rcc's own stack calling convention (arguments pushed as whole words,
  caller cleanup, frame pointer in `$fp`/`$s8`), not o32, has hardware
  multiply/divide through HI/LO, fills every branch/jump delay slot with a
  NOP, and halts in a self-branch loop with main's result in `$t0`. There is
  no floating point. The assembler, and so `asm { }`, accepts the whole MIPS
  II 32-bit integer instruction set — ALU, shifts, MULT/DIV with
  MFHI/MFLO/MTHI/MTLO, every load/store including LWL/LWR/SWL/SWR and LL/SC,
  branches, branch-likely, branch-and-link, J/JAL/JR/JALR, SYSCALL/BREAK,
  SYNC and the trap-on-condition family — plus the R4000 CP0 instructions
  (MFC0, MTC0, TLBR, TLBWI, TLBWR, TLBP, ERET, CACHE) and the pseudo-ops
  `nop`, `move`, `not`, `neg`, `negu`, `li`, `la`, `b`, `bal`, `beqz`,
  `bnez`. Registers are the o32 names or `$0`–`$31`; memory operands are
  `disp(base)`; `lui`/`ori` take a label as its high/low half. Delay slots
  are never filled or reordered: the word after a branch or jump is its
  slot, and a transfer placed in another's slot is rejected. 64-bit MIPS III,
  MIPS IV, MIPS32, CP1 (FPU), CP2/CP3 and the R3000-only `rfe` are rejected
  with the reason. `tests/isa/mips.txt` lists every accepted form with its
  word (generated by `llvm-mc -triple=mips`) and the rejected forms;
  `tests/mips_assembler_test.cpp` checks all of them;
  `tests/run_mips_asm_tests.sh` checks each instruction group through an
  `asm { }` block against the linked `--format=raw` words
  (`tests/mips/asm/`), the rejections with their C source line
  (`tests/mips/asm_errors/`), and runs `tests/mips/exec/` under
  `qemu-system-mips -M malta -cpu 4Kc`, including delay-slot, branch-likely,
  link-register, HI/LO, unaligned-access and LL/SC behaviour;
  `tests/mips_link_test.py` links separately compiled objects and runs them
  under the same qemu. All three run under `make test`;
  `tests/run_tests.sh --target=r10000` runs the shared C suite under qemu
  but is not part of `make test`. CP0, TLB, cache and trapping instructions
  are verified by encoding only, not executed.
- **riscv32** — RISC-V assembly (own dialect; `Riscv32Assembler.h`),
  targeting the RV32I base integer instruction set plus the M extension
  (`mul`/`mulh`/`mulhsu`/`mulhu`/`div`/`divu`/`rem`/`remu`); every
  mnemonic the assembler accepts encodes the real bit pattern the
  RISC-V unprivileged ISA spec defines, with the dialect's own narrowing
  limited to operand *shapes* (a load/store's base register and
  displacement are two plain comma-separated operands rather than real
  `offset(rs1)` syntax, and `lui`/`addi` resolve a label operand to its
  own upper-20/lower-12 bits automatically instead of needing `%hi()`/
  `%lo()`). A real register machine with a hardware stack, hardware
  `ra` link register, and hardware multiply/divide/remainder (`div`/
  `rem` give the quotient/remainder directly, with no `mfhi`/`mflo`-
  style extra step the way MIPS needs) — like `sparc`, calls are
  simplified to push every argument on the stack rather than use the
  real RV32 `a0`-`a7` register-argument convention, and RISC-V has no
  branch-delay slot at all, so every branch/`jal`/`jalr` takes effect
  immediately. `x0`-`x31` are reachable by their bare number or their
  standard ABI name; this backend's own codegen only ever uses
  `zero`/`ra`/`sp`/`fp`(`s0`)/`t0`-`t6`, plus `s1` as its own internal
  scratch register (this dialect's stand-in for `MipsCodegen.h`'s
  `$at`). Halts in a self-jump (`j`) infinite loop, result in `t0`
  (`x5`). Verified under `qemu-system-riscv32 -M virt -cpu rv32`, run
  by `make test`.
- **riscv64** — RISC-V assembly (own dialect; `Riscv64Assembler.h`), the
  64-bit sibling of `riscv32`: full RV64I (every RV32I mnemonic, operating
  on the full 64-bit register file, plus the RV64-only word-size
  instructions `lwu`/`ld`/`sd`/`addiw`/`slliw`/`srliw`/`sraiw`/`addw`/
  `subw`/`sllw`/`srlw`/`sraw`) plus the M extension at both the full
  64-bit width (`mul`/`mulh`/`mulhsu`/`mulhu`/`div`/`divu`/`rem`/`remu`)
  and the word-size width (`mulw`/`divw`/`divuw`/`remw`/`remuw`); `slli`/
  `srli`/`srai` take a 6-bit shift amount (0-63) rather than RV32's 5-bit
  one, since a register holds 64 bits. Unlike `riscv32` (a genuinely
  32-bit-register machine, needing a software-emulated register pair for
  `long long`), every RISC-V register here is already 64 bits wide, so
  `int` is the only type narrower than a native register: `long`/`long
  long`/every pointer are a full 8-byte register value, generated the way
  `alpha` (another native-64-bit-register target) generates its own -
  one register holds the whole value regardless of C type, with a
  sign/zero-extending truncation step after an operation on a narrower
  `int` - rather than riscv32's own bit-serial 32-bit-register-pair
  emulation; and unlike `alpha`, RV64M's hardware `div`/`divu`/`rem`/
  `remu` cover `long`/`long long` division directly, with no software
  fallback needed at all. Absolute addressing (a global's or function's
  label) still splits into a `lui`/`addi` pair the same `%hi`/`%lo`
  sign-rounding way riscv32's own dialect does, but `lui`/`addi` only
  ever build a *sign-extended* 32-bit value on real RV64 hardware; since
  this target's own base address (`kRiscv64BaseAddress`, 0x80000000, same
  as riscv32's) has bit 31 set, that sign-extension would leave an
  address's own top 32 bits all-ones instead of all-zero, so every such
  load appends a fixed `slli`/`srli`-by-32 pair to zero-extend it back to
  the intended unsigned value - see `Riscv64Codegen.h`'s own header
  comment. The same fix (`canonicalizeAddress()`) is applied to any
  runtime-computed pointer value right before it's dereferenced or
  called through, since this C subset also lets a plain, narrower-than-
  pointer-width integer (most often `int`) stand in for an address (a
  `sum3(int p)`-style raw-pointer-arithmetic idiom, or a dispatch table
  declared `int table[N]`), which `loadOperand()` necessarily sign-
  extends like any other signed `int`. The assembler dialect adds one
  directive riscv32's doesn't need: `dq`, a plain 64-bit data word
  (literal or symbol), used for this target's own 8-byte pointer/`long`/
  `long long` storage - riscv32's `dw`-pair-splitting convention for a
  64-bit literal isn't needed here, since `dq` holds the whole value (or
  symbol relocation) directly. Same calling-convention simplification as
  riscv32 (every argument on the stack, caller cleanup), same self-jump
  halt with the result in `t0` (`x5`). Verified under
  `qemu-system-riscv64 -M virt -cpu rv64`, run by `make test`.
- **powerpc** — classic 32-bit PowerPC assembly (`PowerPCAssembler.h`), big-endian, the
  instruction set every G3/G4 and 32-bit embedded PowerPC core shares. It uses rcc's own stack
  calling convention (arguments pushed as whole words, a `char`/`short` in its word's last bytes,
  a `long long` low word first; caller cleanup; frame pointer in `r31`), not the SVR4 ABI, saves
  the link register through `r0` around every call, uses hardware `mullw`/`mulhwu`/`divw`/
  `divwu` (64-bit division is a software loop), and halts in a self-branch loop with main's result
  in `r3`. The code generator emits no floating point. The assembler, and so `asm { }`, accepts
  the whole 32-bit PowerPC architecture from the Programming Environments Manual: integer
  arithmetic with its `o`/`.` forms, logical/shift/rotate, compare, trap, every load/store form
  (update, indexed, byte-reversed, multiple, string, `lwarx`/`stwcx.`, `eciwx`/`ecowx`), floating
  point (arithmetic, multiply-add, `fsel`, `fres`/`frsqrte`, `fsqrt`, conversions, compares,
  FPSCR moves), branches (`b`/`bc`/`bclr`/`bcctr` with `a`/`l`), condition-register logical
  instructions and moves, `mfspr`/`mtspr`, `mftb`, cache, synchronization and `sc`, and the
  supervisor instructions (`rfi`, MSR and segment-register moves, `dcbi`, `tlbie`/`tlbsync`/
  `tlbia`), since the output runs bare-metal in supervisor mode. It also accepts the appendix F
  simplified mnemonics (`li`, `lis`, `la`, `mr`, `not`, `nop`, `sub`/`subi`/`subic`, `slwi`/
  `srwi`/`rotlwi`/`clrlwi`/`extlwi`/`insrwi`/..., `cmpw`/`cmpwi`/`cmplw`/`cmplwi`, `tw<cond>`,
  `trap`, `b<cond>[l][a]`, `b<cond>lr`/`ctr`, `bdnz`/`bdz` and their CR-bit forms, `bt`/`bf`,
  `blr`/`bctr`/`bctrl`, `crset`/`crclr`/`crmove`/`crnot`, `mtcr`, `mflr`/`mtlr`/`mfctr`/`mtctr`/
  `mfxer`/`mtxer`/`mftbu`). Registers are `r0`–`r31` (plus the codegen's `sp`, `t0`–`t6` and
  `fp`), `f0`–`f31` and `cr0`–`cr7`; condition-register bits are numbers 0–31; memory operands are
  `d(rA)`; `lis`/`ori` take a label as its high/low half. Invalid forms the manual names (an
  update load with `rA` = 0 or `rA` = `rD`, `lmw`/`lswi` loading over `rA`, `cmp` with L=1) are
  rejected, as are 64-bit-only, AltiVec and later-Power-ISA instructions and branch-prediction
  suffixes. `tests/isa/powerpc.txt` lists every accepted form with its word (generated by
  `llvm-mc -triple=powerpc -mcpu=750`, with the few forms llvm-mc lacks or encodes differently
  taken from the manual's tables) and the rejected forms; `tests/powerpc_assembler_test.cpp`
  checks all of them; `tests/run_powerpc_asm_tests.sh` checks each instruction group through an
  `asm { }` block against the linked `--format=raw` words (`tests/powerpc/asm/`), the rejections
  with their C source line (`tests/powerpc/asm_errors/`), and runs `tests/powerpc/exec/` under
  `qemu-system-ppc -M none -cpu G3`, executing the integer, carry/overflow, rotate, branch, CR,
  load/store (including string, multiple, byte-reversed, reservation and `dcbz`), floating-point,
  FPSCR, SPR, segment-register, `rfi`, trap-not-taken, cache and TLB instructions;
  `tests/powerpc_link_test.py` links separately compiled objects and runs them under the same
  qemu. All three run under `make test`; `tests/run_tests.sh --target=powerpc` runs the shared C
  suite under qemu but is not part of `make test`. `mftb`/`mftbu`, `sc`, taken traps, `fsqrt`/
  `fsqrts` (not implemented by the 750), `tlbia`, `dcba`, `eciwx`/`ecowx` and `mtmsr` changes
  other than MSR[FP] are verified by encoding only: qemu's `-M none` machine has no time base
  (reading it crashes qemu) and no exception vectors.
- **sparc** — SPARC V8 assembly (`SparcAssembler.h`), big-endian, 32-bit, with the V8
  hardware multiply/divide (`smul`/`umul`/`sdiv`/`udiv`) assumed present. Real SPARC has
  windowed `%i`/`%l`/`%o` register banks tied to `save`/`restore`, but the code generator doesn't
  use them (a full window traps for an OS to spill, and this bare-metal target has no trap
  table), so `%i`/`%l`/`%o`/`%g` are plain fixed registers and every call gets a conventional
  software stack frame through a dedicated frame-pointer register. It uses rcc's own stack
  calling convention (arguments pushed as whole words, caller cleanup; a char/short argument's
  value sits in its word's last bytes; a `long long` keeps its low word at the lower address),
  fills every branch/call/return delay slot with an explicit `nop`, puts three `nop`s after each
  `wr %y` (a delayed write) before the divide that reads Y, aligns every global to its natural
  boundary, and halts in a self-branch loop with main's result in `%o0`. There is no floating
  point in C. The assembler, and so `asm { }`, accepts the whole V8 integer unit — ALU, tagged
  and multiply-step arithmetic, the cc forms, shifts, SETHI, every load/store including
  doubleword, alternate-space, LDSTUB and SWAP, SAVE/RESTORE, Bicc and FBfcc with `,a`, CALL,
  JMPL, RETT, Ticc, RDY/RDPSR/RDWIM/RDTBR/RDASR, WRY/WRPSR/WRWIM/WRTBR/WRASR (`%asr16`–`%asr31`),
  STBAR, FLUSH and UNIMP — the V8 floating-point unit (every FPop1/FPop2 instruction including
  quad precision, LDF/LDDF/LDFSR, STF/STDF/STFSR/STDFQ), and the manual's synthetic
  instructions (`cmp`, `tst`, `jmp`, `call reg`, `ret`, `retl`, `set`, `not`, `neg`, `inc`,
  `dec`, `inccc`, `deccc`, `btst`, `bset`, `bclr`, `btog`, `clr`, `clrb`, `clrh`, `mov`, trivial
  `save`/`restore`). Syntax is the manual's: `%`-prefixed registers, `[address]` memory
  operands, `%hi(...)`/`%lo(...)`, `b<cc>,a`; comments start with `;`, and an alternate-space
  access writes its ASI as its own operand (`lda [%o1+%o2],0x20,%o0`). The codegen's dialect
  adds bare register names (`fp` there is `%o3`, not `%fp`) and `ldind`/`stind`-style loads and
  stores. Delay slots are never filled or reordered: the word after a delayed transfer is its
  slot, and a transfer placed in another's slot (a DCTI couple) is rejected. Coprocessor
  instructions, SPARC V9 instructions and syntax, and the reserved `%asr1`–`%asr15` are rejected
  with the reason. `tests/isa/sparc.txt` lists every accepted form with its word (generated by
  `llvm-mc -triple=sparc`, except a few hand-derived ones it marks) and the rejected forms;
  `tests/sparc_assembler_test.cpp` checks all of them; `tests/run_sparc_asm_tests.sh` checks
  each instruction group through an `asm { }` block against the linked `--format=raw` words
  (`tests/sparc/asm/`), the rejections with their C source line (`tests/sparc/asm_errors/`), and
  runs `tests/sparc/exec/` under `qemu-system-sparc -M none -cpu Fujitsu-MB86904`, executing
  the integer, carry/borrow, multiply/divide with Y, load/store, register-window, delay-slot and
  annul, state-register, not-taken trap, synthetic and floating-point instructions;
  `tests/sparc_link_test.py` links separately compiled objects and runs them under the same
  qemu. All three run under `make test`; `tests/run_tests.sh --target=sparc` runs the shared C
  suite under qemu but is not part of `make test`. Taken traps, RETT, alternate-space accesses,
  ASR accesses, quad-precision floating point (not implemented by the MB86904), MULScc, the
  tagged-trap forms, STDFQ and FLUSH's effect are verified by encoding only: the `-M none`
  machine has no trap table, and with traps disabled at reset a taken trap halts the CPU.
- **vax780** — 32-bit VAX machine code, assembled in process
  (`VaxAssembler.h`), one shared backend (`isVaxTarget()` in
  `src/main.cpp`) for every VAX model DEC ever shipped: `vax750`/
  `vax730`/`vax725`/`vax782`/`vax784`/`vax785` (the rest of the TTL/ECL
  VAX-11 series), `vax8600`/`vax8650`/`vax8200`/`vax8250`/`vax8300`/
  `vax8350`/`vax8800`/`vax8820`/`vax8830`/`vax8840` (ECL 8000 series),
  `microvax1`/`microvax2`/`microvax3300`/`microvax3400`/`microvax3500`/
  `microvax3600`/`microvax3800`/`microvax3900`/`vaxstation2000`/
  `vaxstation3100`/`vaxstation4000` (single-chip CMOS MicroVAX/
  VAXstation), `vax4000`/`vax6000`/`vax7000`/`vax9000` (later NVAX/CVAX
  era) and `rtvax300` (embedded) all alias it. The compiler only emits
  kernel-set instructions every model implements, so there's nothing
  for a separate Codegen to emit differently - each model's own
  predefined macro (`__VAX8650__`, `__MICROVAX3900__`, etc., always
  alongside the family's `__VAX__`/`__vax__`) is the only thing that
  tells them apart in source. The assembler, and so `asm { }`, accepts
  the full instruction set of the VAX Architecture Reference Manual on
  every alias: the 304 native-mode instructions (the kernel set; F, D, G
  and H floating point; octaword; the character string, decimal string,
  `EDITPC` and `CRC` instructions; the privileged and queue
  instructions), plus `BUGW`/`BUGL`. A subset processor (the MicroVAX,
  VAXstation, CVAX and rtVAX models) omits some of those groups in
  hardware and expects operating-system emulation that a bare-metal rcc
  program doesn't have, so using them there is the program's choice;
  `tests/isa/vax.txt` names each instruction's group. The vector-processor
  extension isn't modeled. Operands use VAX MACRO syntax in every
  addressing mode: `Rn` (`r0`-`r11`, `ap`, `fp`, `sp`, `pc`), `(Rn)`,
  `-(Rn)`, `(Rn)+`, `@(Rn)+`, `D(Rn)`, `@D(Rn)`, short literal or
  immediate `#n` (`S^#n`/`I^#n` to force one; `#1.5` is a floating
  constant, converted exactly to the operand's format), absolute `@#a`,
  PC relative `a` and `@a`, `B^`/`W^`/`L^` displacement sizes, and
  index mode `base[Rx]`; the access-type rules of the manual's Table 2.1
  (no literal as a destination, no register as an address, no PC in
  register mode, a quadword or octaword's register range, the index
  register restrictions) are errors, as are out-of-range values and
  branch displacements. Numbers are decimal, octal with a leading 0, or
  hex with 0x; expressions use C operators; directives are `org`,
  `.byte`/`db`, `.word`/`dh` (16 bits), `.long`/`dw` (32 bits) and
  `name = expr`. Conditional branches only reach a signed byte, so `jbr`
  and `j<cc>` are fixed-size pseudo-branches that hop over a `brw`.
  `asm { }` blocks are checked by this assembler (not the shared
  grammar) and an error names the C source line. Calls use the hardware
  `calls`/`ret` pair with a zero entry mask; arguments are pushed right
  to left and reached through `ap`, locals through `fp`, and results come
  back in `r0` (`r1:r0` for `long long`). There is no `and`, unsigned
  divide or logical right shift, so those become `mcoml`+`bicl`, a
  three-path `divl3`/`extzv` sequence and `extzv`; 64-bit arithmetic
  uses `adwc`/`sbwc`, `emul`, `ashq` and a bit-serial divide, with no
  helper calls. The link base is `0x4000`, the entry stub sets `sp` to
  `0x00100000`, and objects use the ad hoc COFF machine ID `0x5641`, with
  an absolute 32-bit relocation and a longword PC-relative one (for a
  symbolic relative operand). `tests/isa/vax.txt` lists every instruction
  and addressing mode with its encoding (checked by
  `tests/vax_assembler_test.cpp`); `tests/vax/asm/` runs every
  instruction from C `asm { }` blocks on open-simh's `vax780` (the
  privileged ones in kernel mode with a System Control Block and a
  process control block), `tests/vax/asm_errors/` checks rejected asm,
  and `tests/vax_link_test.py` links separately compiled objects
  (`coff`/`elf`/`aout`). `tests/vax/*.c` holds the VAX-only C cases, run
  alongside the shared corpus by `tests/run_tests.sh --target=vax780`,
  and `tests/run_link_tests.sh --target=vax780` covers more cross-object
  linking. `vax_assembler_test` runs under `make test`; the simulator
  checks run in CI. None of its 32 aliases listed above are separately
  runnable here - same backend, provably byte-identical output.
- **avr** — real ATmega328P machine code, scoped to that one chip within the AVR family (own
  operand dialect; `AVRAssembler.h`): 16-bit little-endian instruction words, two words for
  `call`/`jmp`/`lds`/`sts`. The in-process assembler, and so `asm { }`, covers the full avr5
  ("enhanced") core the ATmega328P implements: every ALU, compare and immediate form (with the
  `lsl`/`rol`/`tst`/`clr`/`ser`/`sbr`/`cbr` aliases), `adiw`/`sbiw`, `mul`/`muls`/`mulsu`/
  `fmul`/`fmuls`/`fmulsu`, `movw`, every `ld`/`st` X/Y/Z mode (plain, post-increment,
  pre-decrement) and `ldd`/`std` displacement, `lds`/`sts`, `lpm` (implied, Z, Z+), `spm`,
  `in`/`out`, `sbi`/`cbi`/`sbic`/`sbis`, `bst`/`bld`/`sbrc`/`sbrs`/`cpse`, `bset`/`bclr` and every
  SREG flag alias, `brbs`/`brbc` and all their condition aliases, `rjmp`/`rcall`/`jmp`/`call`/
  `ijmp`/`icall`/`ret`/`reti`, and `nop`/`sleep`/`wdr`/`break`. Pointers are spelled `(r26)`,
  `ai (r26)` (X+), `-(r26)` (-X) and `q(r28)` (Y+q); branch and call targets are flash byte
  addresses. `tests/isa/avr.txt` lists every accepted form with its encoding; register-class
  and range violations, the manual's undefined pointer-overlap forms (`ld r26, X+`), and the
  instructions of larger or XMEGA cores (`elpm`, `eijmp`/`eicall`, `spm Z+`, `xch`/`las`/`lac`/
  `lat`, `des`) are rejected with an error naming the C source line. 32 KB flash (program memory) starting at the real reset vector
  address 0, and 2 KB SRAM (data memory) starting at 0x0100 - a genuine Harvard split, so every
  Global lives in SRAM (`ram`/`lds`/`sts`), never flash, with its initializer run as `sts` code
  once at program start rather than loaded statically (SRAM has no static contents). `int`/
  `short` are 16 bits (one register pair), matching the hardware's native word, not VAX/ARM's 32.
  Real registers throughout, not mcs51/stm8's software pseudo-register/frame-stack style: `r16:
  r17` ("ac") is `genExpr()`'s result for anything up to 2 bytes, `r18:r19` ("bc") the other
  operand, `r26:r27`/`r30:r31` (X/Z) address scratch, and `r28:r29` (Y) the frame pointer - a real
  hardware stack frame (`push`/`pop`, `in`/`out` on SPL/SPH), arguments pushed right to left and
  reached through Y past the saved caller-Y and return address, matching `ir::IR.h`'s own
  Param-offset convention. A `long`/`long long` is staged through four fixed 8-byte SRAM scratch
  buffers instead of splitting more of the 32 registers across every width. Hardware `mul`
  (unsigned 8x8->16) backs both a narrow (3-`mul` 16x16->16) and a wide (schoolbook) multiply; there
  is no hardware divide at any width, so `/`/`%` are a bit-serial restoring-division loop. Real
  `brxx` only reaches a 7-bit signed displacement, so every conditional branch goes through an
  inverted-short-branch-over-a-`jmp` idiom (`safeBranch()`, the same split `MCS51Codegen.cpp`
  uses, not a `j<cc>` assembler pseudo-op). The link base is flash address 0, the entry stub sets
  `SPL`/`SPH` to RAMEND, and objects use the ad hoc COFF machine ID `0x4156`. A Global actually
  *defined* (with an initializer) in an object other than the one with `main` is never initialized
  under real separate compilation (SRAM's own lack of static contents, cross-object - see
  `AVRCodegen.h`'s own header comment); `avr` is the only Harvard-data
  target here wired into `tests/run_link_tests.sh` (`mcs51`, `pic16` and `pic18` have their own
  link tests). Verified under
  `qemu-system-avr -M uno` (a real ATmega328P core, not a from-scratch interpreter);
  `tests/avr/*.c` holds the AVR-only cases (including `asm { }` programs that run under qemu),
  run alongside the shared corpus by `tests/run_tests.sh --target=avr`, and
  `tests/run_link_tests.sh --target=avr` covers cross-object linking; neither is run by `make
  test`. `make test` does run `avr_assembler_test` (the whole manifest) and
  `tests/run_avr_asm_tests.sh` (`tests/avr/asm/*.c` byte checks and `tests/avr/asm_errors/*.c`
  rejections).
- **alpha** — 64-bit DEC Alpha AXP machine code in standard Alpha
  assembler syntax (`addq ra,rb,rc`, `ldq ra,disp(rb)`, `addt/sud fa,fb,fc`;
  `AlphaAssembler.h`): little-endian, fixed-width instruction words. The
  in-process assembler, and so `asm { }`, covers the full architected
  instruction set of a 21264-class CPU: every integer load/store (including
  `ldq_u`/`stq_u` and the locked `ldl_l`/`ldq_l`/`stl_c`/`stq_c`), integer
  arithmetic, scaled add/subtract, compares, `cmpbge`, logical and
  conditional-move, shift and byte-manipulation (`ext`/`ins`/`msk`/`zap`),
  multiply (with `/v`), the opcode-0x18 barrier/prefetch/`rpcc`/`rc`/`rs`
  group, every branch and jump form, VAX F/G and IEEE S/T floating point
  with every architected rounding/trap qualifier, FP loads/stores, compares,
  conversions, copy-sign, `fcmov`, FPCR access, the BWX (`ldbu`/`ldwu`/`stb`/
  `stw`/`sextb`/`sextw`), FIX (`itof*`/`ftoi*`/`sqrt*`), CIX (`ctpop`/`ctlz`/
  `cttz`) and MVI extensions, `amask`/`implver`, `call_pal` with the
  architected PALcode names (`halt`, `draina`, `bpt`, `bugchk`, `imb`,
  `rduniq`, `wruniq`, `gentrap`), and the standard pseudo-instructions
  (`nop`, `unop`, `fnop`, `mov`, `clr`, `not`, `negl`, `negq`, `sextl`, `fmov`,
  `fneg`, `fabs`, `fclr`, `or`, `andnot`, `xornot`). `tests/isa/alpha.txt`
  lists every accepted form with its instruction word; the PALcode-reserved
  opcodes (`hw_*`, implementation-specific), unassigned `call_pal`
  functions, invalid qualifier combinations and anything else are rejected
  with an error naming the C source line. Unlike every 32-bit-register
  backend here, `long`/`long long` are the real, native 64-bit quadword -
  one register, not a word pair - so wide arithmetic needs no cross-word
  carry juggling at all; only narrowing a result back down to `int` (or
  narrower) needs extra care, since Alpha's own arithmetic/shift
  instructions are always 64-bit. There is no absolute-addressing memory
  operand (`lda`/`ldah` build an address a register at a time) and no
  integer divide instruction at all - a genuine, well-known omission from
  the real ISA - so `/`/`%` always run a bit-serial restoring-division
  loop, for both `int` and `long long`. Calls go through `jsr`/`ret` (the
  real Alpha calling convention's `pv`/`t12` register holds the callee's
  address), arguments are pushed right to left and reached through `fp`,
  and comparisons produce a 0/1 boolean directly (`cmpeq`/`cmplt`/`cmple`
  and their unsigned `cmpult`/`cmpule` counterparts) rather than setting
  any condition-code register - Alpha has none. The link base is
  `0x00120000`, the entry stub sets `sp` to `0x00200000`, and objects use
  the real historical Windows NT/Alpha COFF machine ID `0x184`. No SIMH or
  qemu target here can run bare Alpha code without a real PALcode image
  (confirmed directly against `qemu-system-alpha`), so
  `tests/run_tests.sh --target=alpha`/`tests/run_link_tests.sh
  --target=alpha` instead drive a small from-scratch Alpha core, the same
  idea as `8008`'s own; `tests/alpha/*.c` holds the Alpha-only cases. Those
  are not run by `make test`; `tests/alpha_assembler_test.cpp` (every
  manifest entry) and `tests/run_alpha_asm_tests.sh` (`tests/alpha/asm/`,
  each instruction group through an `asm { }` block, checked by comparing
  the linked `--format=raw` bytes, and `tests/alpha/asm_errors/`, rejected
  instructions) are. Floating-point and most non-codegen instructions are
  verified by encoding only, not executed.
- **saturn** — a deliberately simplified, byte-addressed model of the HP
  Saturn (the 4-bit/nibble-oriented CPU in the HP48/HP49 calculator
  series), not a real nibble-accurate one: real nibble-level addressing
  and bit-packed instruction encoding would need a bespoke sub-byte
  relocation scheme this project's linker has no support for, so this
  backend instead models the chip at the word level pdp7's own backend
  already proved out, just byte- rather than word-addressed. Five
  Saturn-style registers - `a`/`c`/`b` (general-purpose, real Saturn
  register letters) and `d0`/`d1` (real Saturn address registers, used
  here as this backend's stack pointer and frame pointer), each 32 bits -
  plus mnemonics evoking real Saturn assembly (`goto`/`gosbvl`/`rtn`,
  real-register names); the actual encoding (`SaturnAssembler.cpp`) is
  this backend's own byte layout, not real Saturn nibble-level machine
  code. The dialect is 39 instructions plus `dw`/`dh`/`db`/`org`/equates:
  `halt`, `rtn`; `clr`/`inc`/`dec`/`neg`/`not`/`pop`/`jmpr`/`gosbvlr` on
  one register; `mov`/`add`/`sub`/`and`/`or`/`xor`/`cmp` and
  `shl`/`shr`/`sar` (count 0-31) with a register or 32-bit immediate
  source; `goto`/`gosbvl` and the signed (`je`/`jne`/`jl`/`jle`/`jg`/`jge`)
  and unsigned (`jb`/`jbe`/`ja`/`jae`) branches to an absolute address;
  `push` of a register or immediate; and `ld`/`ldb`/`ldh`,
  `st`/`stb`/`sth` through `[reg]`, `[reg+disp]`, `[reg-disp]` or an
  absolute `[addr]`. `tests/isa/saturn.txt` lists every form with its
  bytes. The same assembler handles C `asm { }` blocks and rejects, with
  the C source line and the offending statement, unknown mnemonics, wrong
  operand counts or forms, unknown registers, numbers that don't fit in
  32 bits, out-of-range `db`/`dh` values and shift counts, duplicate or
  register-named symbols, and real Saturn syntax this model doesn't have
  (field-select forms such as `A=A+B A`, `P=5`, the `r0`-`r4`/`d`/`p`/
  `st` registers, and mnemonics such as `lchex`/`rtncc`/`gosub`). HP never
  published an official Saturn instruction set manual; the real
  instruction set as documented by HP's SASM assembler reference (hosted
  on hpcalc.org) is summarized at the end of the manifest as not modeled.
  Real Saturn hardware has no multiply or divide instruction, so both are
  software routines (`saturnRuntimeAsm()`'s `__mul32`/`__udivmod32`, and
  `__mul64`/`__udivmod64`/`__sdivmod64` plus the `__shl64`/`__shr64`/
  `__sar64` shifts for 64-bit operands) called like any other function.
  `char`/`short` get their own narrower `ldb`/`ldh`/`stb`/`sth` access;
  `int`/pointers use a plain 4-byte `ld`/`st`; `long` and `long long` are
  both 64 bits, handled as two 4-byte chunks, with carry/borrow recovered
  via an unsigned-wraparound `cmp`+`jb` test (no hardware carry flag to
  chain through otherwise). `'@'` fixed placement isn't supported (a
  compile error, not silent corruption) - the shared
  `place.c`/`identical_code_folding_addr_exclusion.c` tests are skipped
  for this target. The link base is `0x1000`, the entry stub sets `d0`
  to `0xF000`, and objects use the ad hoc COFF machine ID `0x5A74`; the
  linked-output format name is `raw`, the same shared `RawFormat` writer
  name used for the single-file compile format. No real or
  mainstream Saturn emulator exists for headless, scriptable register
  checks (x48/emu48 are interactive HP48/HP49 calculator emulators, not
  bare Saturn cores, and would run real nibble code, not this dialect),
  so tests run on `tests/saturn_sim.py`, a small from-scratch interpreter
  for this dialect, the same idea as `8008`'s/`alpha`'s own.
  `tests/saturn_assembler_test.cpp` (every manifest entry) and
  `tests/run_saturn_asm_tests.sh` (`tests/saturn/asm/`, every instruction
  executed from an `asm { }` block with its bytes checked;
  `tests/saturn/asm_errors/`, rejected instructions under both `raw` and
  `coff`; `tests/saturn/*.c`; and the separately compiled
  `tests/saturn/link/` pairs) are run by `make test`;
  `tests/run_tests.sh --target=saturn` and `tests/run_link_tests.sh
  --target=saturn` are not.
- **tms320c6713** — TMS320C6713 (TI C67x floating-point VLIW DSP) machine
  code in TI's own assembly syntax (`Tms320C6713Assembler.h`). The
  generated code issues one instruction per execute packet and uses only
  the B register file: B0 is `genExpr()`'s result and the predicate of
  every conditional branch (`[B0] B`/`[!B0] B` after a CMP*), B1/B2/
  B4..B12 are scratch, B13 permanently holds 0 (set once at entry), B14
  is the frame pointer, B15 the stack pointer and B3 the return address
  (the TI C6000 ABI's roles for those three). Pipeline hazards are handled
  by NOP padding rather than scheduling - every branch is followed by 5
  NOPs, every load by 4, every 16x16 multiply by 1, as SPRU733A gives
  their delay slots. There is no integer divide instruction, so `/`/`%`
  run a restoring-division loop, and `int*int` is built from the 16x16
  `MPY`/`MPYHL`/`MPYLH`; `int` and `long` are 32 bits, `long long` a
  register pair. There is no float type on this target. Whole-program
  `raw` only, with no relocatable object format and so no `--link`; the
  link base is `0x00020000` and the entry stub sets `B15` to
  `0x00100000`, branches to `main` and ends in a `halt: B halt` loop with
  main's return value in B0. Global variables, initialized or not, are
  stored in the image itself.

  `asm { }` blocks get the full C62x/C67x instruction set from TI's
  SPRU733A (TMS320C67x/C67x+ DSP CPU and Instruction Set Reference
  Guide): all 108 C67x mnemonics of its Table B-1, every operand form on
  every unit they run on (.L1/.S1/.M1/.D1, .L2/.S2/.M2/.D2), A0-A15 and
  B0-B15, 40-bit long and 64-bit double register pairs (`A1:A0`), the
  cross path (`ADD .L2X A4,B5,B3`), every load/store address mode
  (`*R`, `*+R[n]`, `*-R[n]`, `*++R[n]`, `*--R[n]`, `*R++[n]`, `*R--[n]`
  with a constant or register offset, `(n)` byte offsets, and the 15-bit
  `*+B14[n]`/`*+B15[n]` forms on .D2), `LDDW`, branches by displacement,
  register, IRP and NRP, `MVC` to and from the C67x control registers,
  predication on B0/B1/B2/A1/A2, the single- and double-precision
  floating-point instructions, the pseudo-operations `MV`/`NEG`/`NOT`/
  `ZERO`/`MVKL`/`MVKLH`, and `NOP n`/`IDLE`. A functional unit can be
  written as its own word (`.L2`), glued to the mnemonic (`ADD.L2`) or
  left out. `tests/isa/tms320c6713.txt` lists 1028 encodings, each also
  checked against GNU objdump's tic6x disassembler. Rejected with the C
  source line and the offending statement: unknown mnemonics (including
  other architectures' and rcc's own earlier `BZ`/`BR` spellings), C64x
  instructions, registers (A16-A31/B16-B31), predicate A0 and `.D1T2`
  unit spellings, the C67x+-only instructions (`ADDSP`/`ADDDP`/`SUBSP`/
  `SUBDP` on .S, `MPYSPDP`, `MPYSP2DP`), instructions on a unit or side
  that doesn't have them, a missing or unused `X`, two cross-path
  sources, wrong operand counts or types, bad register pairs, constants,
  offsets, NOP counts, branch distances and `db`/`dh` values out of range,
  misaligned byte offsets, reading a write-only or writing a read-only
  control register, predicated NOP/IDLE, duplicate or register-named
  labels, and data that leaves the following code misaligned. VLIW
  parallel execute packets are out of scope: a `||` parallel bar is
  rejected, so every instruction is its own execute packet and nothing
  validates packet rules (unit conflicts, fetch-packet boundaries); the
  generated code never needs them. The assembler adds no NOPs, so an
  asm block owns its own delay slots.

  No open-source TMS320C6713 simulator exists (TI's Code Composer Studio
  simulator is proprietary and interactive), so tests run on
  `tests/tms320c6713_sim.py`, an instruction-level C67x model written
  from SPRU733A: both register files, predication, the per-instruction
  delay slots (a result read too early still holds the old value),
  branches relative to the fetch packet, multi-cycle NOPs cut short by a
  branch, every address mode, 40-bit longs, and single- and
  double-precision floating point for normal numbers in
  round-to-nearest. It reports, rather than guesses at, what it doesn't
  model: misaligned word/halfword accesses, denormals/infinities/NaNs,
  `RCPSP`/`RSQRSP`/`RCPDP`/`RSQRDP`, `IDLE`, circular addressing and
  interrupts. `tests/tms320c6713_assembler_test.cpp` (every manifest
  entry) and `tests/run_tms320c6713_asm_tests.sh` (`tests/tms320c6713/
  asm/`, instruction groups executed from `asm { }` blocks on the
  simulator; `tests/tms320c6713/asm_errors/`, rejected instructions; and
  every manifest encoding and rejection compiled from a C `asm { }`
  block) are run by `make test`; `tests/run_tests.sh --target=
  tms320c6713` (the shared C corpus plus `tests/tms320c6713/*.c`) is
  not.
- **parrotvm** — PIR (Parrot Intermediate Representation) text
  (`src/codegen/parrotvm/ParrotVmCodegen.h`) for the Parrot virtual
  machine (Parrot 8.2.0, its last release), the register-based VM
  originally built for Perl 6/Rakudo. Parrot has no raw-memory
  instruction, so every `Slot` (global, local, param, scalar or array)
  lives in one synthetic address space - a global `ResizableIntegerArray`
  PMC named `mem`, one cell per byte address, a value stored whole in the
  cell at its address. Globals are laid out from address 1 up in
  declaration order (address 0 is the null pointer); call frames are
  bump-allocated down from the top. Only expression intermediates use
  Parrot's `$I` registers. Calls use Parrot's own sub calls; a function
  pointer is an index into a table of Sub PMCs. `int`/`long` are 32 bits
  and wrap, `long long` is Parrot's 64-bit INTVAL; C's `/` and `%`
  truncate (Parrot's `mod` op rounds toward negative infinity, so `%` is
  computed from `div`), and `unsigned long long` comparison, division,
  remainder and right shift are built from signed ops plus `lsr`. There is
  no `float`/`double` and no runtime library: a call to a function the
  program never defines is a compile error. `_start` passes main's return
  value to the `exit` op, so it is the process exit status. Whole-program
  only: `assembledFormats()` is just `raw` (the same PIR text as
  `--format=asm`, which `parrot` compiles itself) and there is no
  `--link`.

  `asm { }` blocks hold Parrot op instructions in PIR's op form
  (`add $I0, $I1, 5`, `set mem[$I2], $I0`, `lt $I0, 10, loop`) and
  `label:` lines, one per line, `#` comments allowed. rcc checks each line
  against Parrot 8.2.0's core op table (`src/codegen/parrotvm/
  ParrotOpTable.inc`, the 1131 variants of Parrot's `src/ops/core_ops.c`,
  listed in `tests/isa/parrotvm.txt`) and picks the variant the same way
  IMCC does from the operand types, including IMCC's rewrites (`isgt`/
  `isge`/`gt`/`ge` swapped to `islt`/`isle`/`lt`/`le`; an integer operand
  of a float op made a float). Operands are `$I`/`$N`/`$S`/`$P` registers
  0-999 (rcc's own temporaries start at 1000), integer, float and string
  constants, labels, the PMC locals `mem`, `regs` (`regs[0]` is the stack
  pointer) and `funcs`, and a key after a PMC (`$P0[$I1]`, `$P0[3]`,
  `$P0['k']`, `$P0[$P1]`). A label is local to its function and may be
  defined once per function, in any of its asm blocks; labels starting
  with `rcc` are reserved. An asm block can reach a C global through
  `mem` at its address. Rejected, with the C source line: an unknown op
  (including MoarVM or hardware mnemonics and ops from Parrot's dynamic
  op libraries, which need `.loadlib`), an operand count or operand types
  no variant takes, a raw integer where a label belongs or a label where
  a value belongs, a label not defined in the function, bad register
  names (`$X0`, PASM-style `I0`), out-of-range registers and integer
  constants, PIR directives (`.local`) and PIR's infix/call syntax
  (`$I0 = 5`). 1029 of the 1131 variants can be written this way; the
  other 102 take a PMC-constant operand, which only a PIR `.const`
  declaration provides.

  No `parrot` binary is available to the tests (it is no longer
  packaged), so `tests/run_tests.sh --target=parrotvm` runs the EXPECT
  corpus plus `tests/parrotvm/*.c` on `tests/parrot_pir_sim.py`, an
  interpreter for the PIR subset rcc emits and the integer, branch and
  output ops, with semantics taken from Parrot 8.2.0's `src/ops/*.ops`.
  It is not Parrot itself: the PIR has not been run through IMCC.
  `tests/run_parrotvm_tests.sh` checks the asm errors in
  `tests/parrotvm/asm_errors/`, the exit statuses in
  `tests/parrotvm/exit_status/`, that every manifest example compiles from
  a C `asm { }` block, and `--dump-asm`. `tests/parrotvm_asm_test.cpp`
  resolves every manifest example to its exact variant and opcode number;
  `tests/parrotvm_ops_manifest_test.py` checks the manifest against
  `ParrotOpTable.inc` and, given one, Parrot's own `core_ops.c`;
  `tests/parrotvm_codegen_test.cpp` checks the generated PIR's shape.
- **vex** — Vex (`src/codegen/vex/VexCodegen.h`, `/Users/tom/projects/vex`), v1.4: a
  9-register (`R0`-`R8`, 32-bit), byte-addressed register machine - no dedicated data
  stack, no stack-relative addressing mode at all; the one return stack holds return
  addresses (`CAL` pushes, `RET` pops), `PSH`/`POP` scratch values, and interrupt
  entry/`IRET`'s saved PC, all sharing the same region of ordinary memory, addressed
  through `R8` - an ordinary register, read and redirected with `MOV`/`LD`/`ST`/
  arithmetic exactly like `R0`-`R7`, with no separate `GSP`/`SSP` opcode. (An earlier
  v0.x was a uxn-style stack machine with zero general-purpose registers; this backend
  was rewritten, not patched, for the switch to a register machine.) This backend looks
  like every other small-register-file target here rather than a stack-machine port: a
  register holds one live value at a time, and a *separate*, backend-owned software
  stack - synthesized from `LD`/`ST` through a register this backend maintains as its
  own stack pointer - is the real spill area for anything beyond what its handful of
  named registers (see `VexCodegen.h`'s own class comment for the exact convention) can
  hold live at once. `PSH`/`POP`/`IRET`/`SEI`/`CLI`/`HLT` are real instructions
  (`VexAssembler.h`), available from an `asm { }` block for a hand-written interrupt
  handler/scheduler, but ordinary C codegen never emits them itself: C has no notion of
  an interrupt handler or scheduler, and spilling expressions or call frames through the
  one return stack instead of this backend's own unbounded one would risk the
  unbalanced-push hazard that stack's sharing brings, for no benefit. Every function,
  recursive or not, gets a uniform
  frame-pointer/stack-pointer-relative stack frame, reusing
  `IRBuilder`'s generic `Slot::frameOffset` the same way `M6809Codegen.cpp` does - unlike
  the old stack machine, a recursive function can have an array/struct Local or take `&`
  of one (real, `LD`/`ST`-addressable memory now, not an unaddressable shared return
  stack). `char`/`short`/`int`/`long` are all one 32-bit cell (the machine has no
  narrower `LD`/`ST`); an explicit or implicit narrowing conversion still masks and
  sign-extends correctly, but a bare `char`/`short` variable's own storage never
  silently wraps on overflow the same way real 8-/16-bit storage would. `long long` and
  `struct` still aren't supported (see `VexCodegen.h`'s own class comment for the
  former's reason - no carry/overflow flag at all; unrelated to the register redesign).
  `DIV` is unsigned-only and there's no shift instruction, so signed `/`/`%` and a
  variable-count `<<`/`>>` go through small shared runtime routines (software long
  division's sign-then-magnitude trick, and repeated doubling/halving) emitted once per
  program, or once in every object-mode link's entry object. `--format=raw` is a flat
  ROM a vendored reference interpreter (`tests/sim/vex/vex.c`) loads at `0x0100` and
  runs for real; `--format=coff`/`--link` support real separate compilation
  (`src/rt/vex/` is a real runtime library: console I/O through the machine's own
  `DEI`/`DEO` reference devices). `main`'s return value is left untouched in `R0` at the
  normal halt (`RET` popping a zero word off the return stack, which a program never
  legitimately writes there), rather than becoming a process exit code - this machine
  has no stronger OS/exit-code convention of its own; a program that wants a specific
  exit status writes it explicitly via `vex_exit()` (`DEO` to port `0x00`).
- **moarvm** — real binary MoarVM bytecode (`src/codegen/moarvm/MoarVmCodegen.h`,
  `src/codegen/moarvm/MoarVmAssembler.h`), the bytecode interpreter behind Rakudo/Raku. The
  file format, op numbers and operand shapes are MoarVM 2026.11's (bytecode version 7); MoarVM
  numbers its ops by position in its own `src/core/oplist`, so a much older or newer MoarVM
  may number some of them differently. Unlike `parrotvm`/`vex`, MoarVM has no textual assembly
  form at all, so `generate()` builds the final bytecode bytes directly via `MoarVmAssembler`
  (a programmatic op encoder, driven by method calls rather than parsed text); `--format=raw`
  is that same binary, byte for byte, and `--dump-asm` writes a per-frame op listing to
  `build/<name>.moarvm.lst`. For the same reason `asm { }` blocks are a compile error on this
  target. `MoarVmAssembler` emits exactly the ops listed in `tests/isa/moarvm.txt` and refuses
  every other op; it checks each register operand against its local's declared type (the same
  check MoarVM's own loader makes). Only one source file per program: there is no object
  format or linker for this target, so a multi-file program is one file plus `#include`s.

  Every C value is one native MoarVM `int64` register, and every `Slot` (global, local, param,
  scalar or array) lives in one flat `int64` array object (`atpos_i`/`bindpos_i`), one array
  cell per storage unit, addressed the same way every other backend's own Slots are. A value
  occupies only its first cell (an `int` at address `a` is all of `mem[a]`; `mem[a+1..a+3]` stay
  unused), so reading an object's individual bytes through a `char *` sees the low byte at
  offset 0 and zero at the others. `char`/`short`/`int`/`long` values are wrapped to their 8/16/
  32/32-bit width and sign- or zero-extended on every store, load, arithmetic result, conversion
  and return, so they overflow exactly as on a 32-bit target; `long long` is the register
  itself. Signed `/` truncates toward zero (MoarVM's `div_i` floors, so the quotient is taken of
  `a - a % b`), and `unsigned long long` `/`, `%` and ordered comparisons use MoarVM's `div_u`/
  `mod_u`/`lt_u`-family ops on `uint64` registers, with `>>` made logical by a masked first step.

  A MoarVM frame (this format's unit of code, roughly a function activation) has no storage
  that automatically persists across separate invocations without real lexical-scope nesting,
  which this backend doesn't build, so the flat array (`mem`) and a parallel table of every
  function's code object (`funcs`, for `&fn`/a call through a function pointer) are built once
  by a synthetic entry frame and passed as the first two actual parameters of every call this
  backend ever emits; the bump-allocated per-call stack has nowhere persistent to live either,
  so `mem[0]` itself is reserved for it (every Global's own offset starts at 1). The stack starts
  65536 cells above the globals and grows down toward them, with no overflow check. Every call -
  direct or through a function pointer - goes through MoarVM's builtin `lang-call` dispatcher,
  which needs no HLL configuration or serialization-context setup, and every generated frame
  returns via `return_i` (even a `void` C function, returning 0) so a call site that doesn't
  statically know its callee's voidness (a function pointer) can always use one calling
  convention. The entry frame passes `main`'s return value to MoarVM's `exit` op, so it becomes
  `moar`'s process exit status (low byte only, as for any process). This backend has no
  hardware, so there is no runtime library the way `src/rt/<machine>/` is for a real machine;
  the one exception is `extern void moarvm_say(char *s)`, a name this backend recognizes
  directly (not a real call) and lowers to a loop that walks a NUL-terminated byte string out of
  `mem` and prints it via MoarVM's own `say` op - the only output primitive this target has at
  all. Any other `extern` function call is a compile error.

  Verification: `tests/isa/moarvm.txt` lists every emitted op with expected bytes computed from
  MoarVM's own generated op table (`share/nqp/lib/MAST/Ops.nqp`), not from rcc's encoder;
  `tests/moarvm_ops_manifest_test.py` re-checks it against an installed `Ops.nqp`, and
  `tests/moarvm_assembler_test.cpp` checks `MoarVmAssembler` against it byte for byte and has
  `moar --dump` decode every entry back. There is no second, independent MoarVM assembler to
  cross-check against (MAST is an NQP object API, not a text format), so the encodings rest on
  MoarVM's own table plus its own decoder and loader - a weaker standard than the hardware
  manuals and second assemblers behind the CPU targets' manifests. Execution is real:
  `tests/run_tests.sh --target=moarvm` runs every shared `// EXPECT:` test (plus
  `tests/moarvm/*.c`) under `moar`, printing `main`'s full 64-bit result through a generated
  wrapper; `tests/run_moarvm_tests.sh` covers exit status, `--dump-asm` and the compile errors
  above; and `tests/moarvm_codegen_test.cpp` compiles small hand-built `ir::Program` values and
  runs them, skipping (not failing) wherever `moar` isn't on `PATH`.

Every global variable is a single statically allocated word; every Local
and Param lives in a per-call frame that each backend builds on whatever
stack (hardware or software) its target provides, so direct and
indirect/mutual recursion compute correctly everywhere — bounded by that
backend's own real limit (available memory for a software stack, or a
fixed-depth hardware call stack on `8008`/`pic16`/`pic18` that can't be
extended).

The same C subset compiles to every target, each predefining its own
macro for `#ifdef`-gated code (an alias target defines both its base
target's macro and its own): `__PDP1__`, `__PDP7__`, `__8086__` (also for
`8088`, plus `__8088__`; also for `8086-dos`, plus `__MSDOS__`; also for
`i286`/`i286-dos`, plus `__80286__`, and `__MSDOS__` again for `i286-dos`),
`__6502__` (also for `atari2600`/`2a03`/`65c02`, plus `__ATARI2600__`/
`__2A03__`/`__65C02__`), `__68000__` (also for `mc68328`, plus
`__MC68328__`), `__PDP11__`, `__PDP10__`, `__8080__`, `__Z80__` (also for
`z80-coleco`, plus `__COLECO__`), `__6809__`, `__8008__`, `__STM8__`,
`__STM32__`, `__I386__`, `__M16C__` (also for `m30626fjpfp`, plus
`__M30626FJPFP__`), `__PIC16__`, `__PIC18__`, `__R10000__` (also for
`r4000`, plus `__R4000__`), `__riscv` (also `__riscv32__`/`__riscv64__`, for `riscv32`/`riscv64`
respectively), `__CORTEX_M3__` (also for `cortex-m4`/
`cortex-m7`, plus `__CORTEX_M4__`/`__CORTEX_M7__`), `__MCS51__` (also for
`8051`/`8052`/`8031`/`8032`, plus each one's own `__8051__`/`__8052__`/
`__8031__`/`__8032__`), `__ARMV7A__`, `__ARMV8A__` (also `__aarch64__`),
`__POWERPC__` (also `__ppc__`), `__SPARC__` (also `__sparc__`), `__VAX__`
(also `__vax__`, for every VAX alias listed under `vax780` above, plus
each one's own uppercased name as its own macro - `__VAX780__`,
`__VAX8650__`, `__MICROVAX3900__`, `__VAXSTATION4000__`, `__RTVAX300__`,
etc.),
`__AVR__` (also `__AVR_ATmega328P__`), `__ALPHA__`
(also `__alpha__`), `__SATURN__`, `__TMS320C6713__` (also
`__tms320c6713__`), `__PARROTVM__`, `__VEX__`, `__MOARVM__` — see `src/main.cpp`'s
`predefinedMacros` setup in `main()`.
