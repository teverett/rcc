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
  object. `src/rt/msdos/` provides an `INT 21h` runtime library covering the DOS 2.0
  handle-based services (function numbers and register conventions from Ralf Brown's
  Interrupt List): console and character devices (`dos_putchar`/`dos_puts`/`dos_print`/
  `dos_getchar`/`dos_getch`/`dos_getch_raw`/`dos_gets`/`dos_kbhit`/`dos_direct_input`/
  `dos_direct_output`/`dos_flush_input`, functions 01h-0Ch, plus AUX/PRN through
  `dos_aux_getchar`/`dos_aux_putchar`/`dos_printer_putchar`, 03h-05h); files
  (`dos_create`/`dos_open`/`dos_close`/`dos_read`/`dos_write`/`dos_delete`/`dos_rename`/
  `dos_seek`/`dos_seek_long`, 3Ch-42h and 56h; `dos_get_attr`/`dos_set_attr`, 43h;
  `dos_get_ftime`/`dos_set_ftime`, 57h; `dos_dup`/`dos_dup2`, 45h/46h;
  `dos_ioctl_get_info`, 44h/00h); directory search (`dos_find_first`/`dos_find_next`
  and `dos_find_name`/`_attr`/`_time`/`_date`/`_size`, 4Eh/4Fh through a private DTA set
  with 1Ah, so the PSP's command tail is never overwritten); directories and drives
  (`dos_mkdir`/`dos_rmdir`/`dos_chdir`/`dos_getcwd`, 39h-3Bh/47h; `dos_get_drive`/
  `dos_set_drive`/`dos_disk_reset`, 19h/0Eh/0Dh; `dos_disk_free` and its geometry
  accessors, 36h); date and time (`dos_date_*`/`dos_time_*` getters, 2Ah/2Ch, and
  `dos_set_date`/`dos_set_time`, 2Bh/2Dh); system settings (`dos_version_major`/`_minor`,
  30h; `dos_get_break`/`dos_set_break`, 33h; `dos_get_verify`/`dos_set_verify`, 54h/2Eh;
  `dos_get_vector`/`dos_set_vector`, 35h/25h); processes (`dos_exit`, 4Ch; the command
  tail via `dos_cmdline_len`/`dos_cmdline_char` from PSP offsets `0x80`/`0x81`;
  `dos_exec` plus `dos_exec_exit_code`/`dos_exec_exit_type`, 4Bh/00h and 4Dh); memory
  (`dos_shrink_program`/`dos_alloc`/`dos_free`/`dos_resize`, 4Ah/48h/49h); far memory
  access (`dos_cs`, `dos_far_peek`/`dos_far_peekw`/`dos_far_poke`/`dos_far_pokew`/
  `dos_far_read`/`dos_far_write`, through `es:` segment overrides); and the environment
  (`dos_env_segment` from PSP offset `0x2C`, `dos_getenv`). Status-returning calls
  return a non-negative result or a negated DOS error code. A `.com` program owns all
  free memory when it starts, so `dos_alloc()` and `dos_exec()` first shrink the
  program's block to the 64KB segment it runs in; `dos_exec()` saves SP in the code
  segment and restores SS:SP after `INT 21h`/4Bh, which DOS 2.x returns from with every
  register but CS:IP destroyed. Not provided: the FCB functions (superseded by the handle
  functions), 31h (terminate and stay resident - an rcc function can't be an interrupt
  handler), 38h (its buffer layout differs between DOS 2.x and 3.0+), 4Bh/01h and 03h
  (load without executing, load overlay) and anything from DOS 3.0 on. Every staging
  global is read/written through `[g_name]` inside `asm { }`; a bare `g_name` is the
  global's address as an immediate. `tests/run_msdos_rt_tests.sh` runs the library
  under DOSBox-X, with output and input checked through DOS redirection.

  `src/rt/pcbios/` is a second, independent runtime library for this same `8086-dos`
  target/ABI, for an IBM 5160 (PC/XT)-class machine calling the BIOS directly instead of
  going through DOS. Grouped by interrupt:
  - `INT 10h` video: `pcbios_set_mode`, `pcbios_set_cursor_shape`, `pcbios_putchar`/
    `pcbios_putchar_color`/`pcbios_puts` (teletype), `pcbios_set_cursor`/
    `pcbios_cursor_row`/`pcbios_cursor_col`/`pcbios_cursor_shape_start`/
    `pcbios_cursor_shape_end`, `pcbios_light_pen` and its four position accessors,
    `pcbios_write_attr`/`pcbios_write_char`/`pcbios_write_string`,
    `pcbios_select_active_page`, `pcbios_scroll_up`/`pcbios_scroll_down`/
    `pcbios_clear_screen`, `pcbios_peek_char`/`pcbios_peek_attr`,
    `pcbios_set_background`/`pcbios_set_palette` (CGA), `pcbios_get_video_mode`/
    `pcbios_get_video_columns`/`pcbios_get_video_page`, `pcbios_write_pixel`/
    `pcbios_read_pixel`.
  - `INT 11h`/`12h`: `pcbios_equipment`, `pcbios_memory_size_kb`.
  - `INT 13h` disk, one 512-byte sector at a time through a shared buffer
    (`pcbios_buf_get`/`pcbios_buf_set`), addressed by CHS with the full 10-bit cylinder
    (0-1023): `pcbios_disk_reset`, `pcbios_disk_read`/`pcbios_disk_write`/
    `pcbios_disk_verify`, `pcbios_disk_format_track`, `pcbios_disk_seek`/
    `pcbios_disk_ready`/`pcbios_disk_recalibrate` (fixed disks), `pcbios_disk_changed`,
    `pcbios_disk_last_status`, `pcbios_disk_get_params` with `pcbios_disk_cylinders`/
    `pcbios_disk_heads`/`pcbios_disk_sectors_per_track`/`pcbios_disk_count`, and
    `pcbios_disk_type` with `pcbios_disk_type_sectors_high`/`_low`.
  - `INT 14h` serial: `pcbios_serial_init`/`pcbios_serial_send`/`pcbios_serial_receive`/
    `pcbios_serial_receive_status`/`pcbios_serial_line_status`/`pcbios_serial_modem_status`.
  - `INT 16h` keyboard: `pcbios_getchar`/`pcbios_getkey` (ASCII only, or scan code and
    ASCII), `pcbios_haskey`/`pcbios_peekkey`, `pcbios_store_key`, `pcbios_set_typematic`,
    `pcbios_key_shift_status`, and the enhanced-keyboard `pcbios_getkey_ext`/
    `pcbios_peekkey_ext`/`pcbios_key_shift_status_ext`.
  - `INT 17h` printer: `pcbios_printer_putchar`/`pcbios_printer_init`/
    `pcbios_printer_status`; `INT 05h`: `pcbios_print_screen`.
  - `INT 1Ah` time/date: `pcbios_get_system_time`/`pcbios_time_midnight_flag`/
    `pcbios_time_ticks_high`/`pcbios_time_ticks_low`/`pcbios_set_system_time`,
    `pcbios_get_rtc_time`/`pcbios_rtc_hour_bcd`/`pcbios_rtc_minute_bcd`/
    `pcbios_rtc_second_bcd`/`pcbios_rtc_dst_flag`/`pcbios_set_rtc_time`, and
    `pcbios_get_rtc_date`/`pcbios_rtc_century_bcd`/`pcbios_rtc_year_bcd`/
    `pcbios_rtc_month_bcd`/`pcbios_rtc_day_bcd`/`pcbios_set_rtc_date`.
  - `pcbios_exit`, the one DOS call (`INT 21h`/`4Ch`) the library makes, since a `.com`
    process hands control back to DOS that way.

  Out of scope, with the reasons in `pcbios.h`'s closing comment: EGA/VGA/VESA-only
  `INT 10h` services, `INT 13h`'s EDD LBA extensions and controller-specific or AT
  format-preparation calls, `INT 15h`, the `INT 1Ah` RTC alarm and anything else that
  needs an interrupt handler, and `INT 18h`/`19h`. Still `8086-dos`, not a separate target:
  rcc never builds a boot sector, so a BIOS-calling program still needs DOS (or an
  emulator standing in for it, such as DOSBox-X) to get the CPU into real mode with the
  BIOS resident and the program loaded at all - it just never calls back into DOS for
  video/keyboard/disk I/O once running. Its staging globals are named with a `pcbios_`
  prefix, unlike `msdos.c`'s bare `rt_w` through `rt_w5`, so a program can link both
  libraries together (`examples/8086-pcxt/` does). Every call that passes a buffer in `ES`
  (`INT 13h` transfers and format, `INT 10h`/`13h`'s `ES:BP` string) sets `ES` from `DS`
  around the call and restores it, so it works whatever `ES` the caller left. `INT 13h`
  can return status 6 ("disk changed") on the very next operation after a write or media
  insert on real/emulated floppy hardware; the documented recovery (`pcbios_disk_reset()`,
  then retry once) is in `pcbios.h`. `pcbios_write_string()` needs `bp` as a
  general-purpose register (`INT 10h`/`13h`'s `ES:BP` string pointer); `bp` is this
  dialect's frame pointer (`I8086Codegen.cpp`), so it is saved and restored around the
  call inside the same `asm { }` block - any wrapper that needs `bp` for a BIOS call has to
  do the same, or every later local variable access in the caller corrupts silently.
  `tests/run_pcbios_tests.sh` runs the library for real under DOSBox-X
  (`brew install dosbox-x`/`apt-get install dosbox-x`): video/keyboard/equipment/memory-
  size/time/date against a mounted host directory (keyboard reads use keys placed in the
  BIOS buffer with `INT 16h`/`05h`), and disk I/O against a blank `imgmake` floppy image
  and a blank 1000-cylinder fixed-disk image (neither bootable), checking sector
  placement against the image file's own byte offsets. DOSBox-X doesn't emulate
  `INT 13h`/`0Ch` (seek) or `10h` (test drive ready), so those two are checked only for
  passing the BIOS's error status through. A test program can't be named `shift` (or any
  other `COMMAND.COM` internal command name, like `dir`/`copy`/`type`) - DOS runs its own
  internal command instead of launching a same-named external `.com`.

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
  `examples/6502-c64/`; started with `SYS 2049`, since the PRG has no
  BASIC line in front of the code) - both KERNAL call runtime libraries
  built on top of this target, kept in separate directories although the
  two machines share the same KERNAL jump-table addresses. `src/rt/vic20/`
  is built from the VIC-20 Programmer's Reference Guide and Lee Davison's
  commented VIC-20 ROM disassembly. The VIC-20's jump table runs from
  `$FF8A` (`RESTOR`) to `$FFF3` (`IOBASE`): it has no `CINT`/`IOINIT`/
  `RAMTAS` entries, so those are not wrapped. An unexpanded machine has
  3583 bytes for the whole program (`$1001`-`$1DFF`, below the screen at
  `$1E00`), so the library is eight small objects and each wrapper calls
  its KERNAL entry point directly from an `asm { }` block: `vic20.lib`
  (`CHROUT`, strings, clear screen, `GETIN`, blocking key read, `STOP`;
  about 1.5K with a hello-world `main()`), `vic20_con.lib` (home, the
  eight text colors, reverse text, `CHRIN` and line input, `PLOT` cursor
  get/set, `SCREEN` (22x23), `READST`), `vic20_kernal.lib` (a generic
  `v20_kernal()` call taking A/X/Y/carry and returning A, X, Y and carry,
  through a `JMP` instruction built in RAM), `vic20_sys.lib` (`RDTIM`/
  `SETTIM`/`UDTIM`, `SCNKEY`, `MEMTOP`/`MEMBOT` get/set, `IOBASE`,
  `SETMSG`, `SETTMO`, `VECTOR` read/write, `RESTOR`), `vic20_file.lib`
  (`SETLFS`/`SETNAM`/`OPEN`/`CLOSE`/`CHKIN`/`CHKOUT`/`CLRCHN`/`CLALL`,
  `LOAD` at the file's address or a given one, verify, `SAVE`, all
  returning the KERNAL error number), `vic20_iec.lib` (`LISTEN`/`SECOND`/
  `CIOUT`/`UNLSN`/`TALK`/`TKSA`/`ACPTR`/`UNTLK`), `vic20_vic.lib` (the
  6560/6561 VIC at `$9000`: register access, border/background/auxiliary
  colors, inverse mode, volume, the three tone voices and the noise
  voice, screen and color RAM cells (color RAM at `$9400` or `$9600`
  following `$9002` bit 7), raster line and raster wait, light pen) and
  `vic20_io.lib` (the joystick, read from VIA 1 port A and VIA 2 port B
  bit 7 with interrupts off while that bit is an input, paddles and their
  fire buttons). The file and VIC objects need a RAM expansion in
  practice (8K or more moves BASIC to `$1201` and the screen to `$1000`;
  link with `--base='$1201'`). `tests/run_vic20_rt_tests.sh` runs the
  library on `py65` against a model of the VIC-20 KERNAL (`tests/
  vic20_sim.py`), with the ROM's real jump table and RAM vector defaults
  and the unexpanded memory map, not a real KERNAL ROM; under that model
  rcc's frame storage at `$0200` collides with the KERNAL's page-2/3 work
  area and runs into the unpopulated `$0400`-`$0FFF` - see
  `docs/known-bugs.md`. rcc's zero-page registers at `$00`-`$2F` are BASIC's
  work area, which the KERNAL doesn't use. `src/rt/c64/`
  is built from the Commodore 64 Programmer's Reference Guide and split
  into seven objects so a program links only what it uses: `c64.lib`
  (a generic `c64_kernal()` call taking A/X/Y/carry and returning A, X,
  Y and carry; `CHROUT`/`CHRIN`/`GETIN`/`STOP`, line input, text color,
  `PLOT` cursor get/set, `SCREEN`, `READST`), `c64_sys.lib` (`RDTIM`/
  `SETTIM`/`UDTIM`, `MEMTOP`/`MEMBOT` get/set, `IOBASE`, `SETMSG`,
  `SETTMO`, `VECTOR` read/write, `RESTOR`, `CINT`, `IOINIT`, `SCNKEY`),
  `c64_file.lib` (`SETLFS`/`SETNAM`/`OPEN`/`CLOSE`/`CHKIN`/`CHKOUT`/
  `CLRCHN`/`CLALL`, `LOAD` at the file's address or a given one,
  verify, `SAVE`, all returning the KERNAL error number), `c64_iec.lib`
  (`LISTEN`/`SECOND`/`CIOUT`/`UNLSN`/`TALK`/`TKSA`/`ACPTR`/`UNTLK`),
  `c64_sid.lib` (SID voice frequency, pulse width, control, ADSR,
  filter, mode/volume, reset, and the POTX/POTY/OSC3/ENV3 reads),
  `c64_vic.lib` (VIC-II register access, border/background colors,
  screen and color RAM cells, raster line and raster wait, sprite
  position/enable/color/pointer/expansion/multicolor/priority and
  collisions, VIC bank and `$D018` memory setup, bitmap/multicolor/
  extended color modes, screen blanking, light pen) and `c64_cia.lib`
  (joysticks on both control ports, paddles and their fire buttons,
  the CIA 1 time-of-day clock, CIA register access). `RAMTAS` is not
  wrapped, since it clears the zero page and pages 2-3 the running
  program lives in. KERNAL calls that return in X or Y (`RDTIM`,
  `PLOT`, `SCREEN`, `MEMTOP`, `LOAD`'s end address) are read back with
  absolute `stx`/`sty`. `tests/run_c64_rt_tests.sh` runs the library on
  `py65` against a model of the KERNAL and the SID/VIC-II/CIA registers
  (`tests/c64_sim.py`), not a real KERNAL ROM; under that model with the
  6510 I/O port at `$0000`/`$0001` and the KERNAL's real RAM vectors, rcc's
  zero-page `ptr` register and its frame storage at `$0200` both collide
  with the machine - see `docs/known-bugs.md`. `--link
  --format=atari` wraps the same linked bytes in the Atari 400/800 DOS
  binary-load segment convention instead - see `src/rt/atari400/` for a
  runtime library built on top of this target (`--base=8192`, `$2000`;
  `examples/6502-atari400/`), in four objects: `atari400.lib` (screen
  editor text output/input on IOCB 0, cursor position/visibility,
  margins, the keyboard buffer, PEEK/POKE), `atari400_cio.lib` (every CIO
  command on any IOCB - OPEN/CLOSE, GET/PUT RECORD, GET/PUT CHARACTERS,
  single-byte GET/PUT, STATUS, generic XIO, and DOS's
  RENAME/DELETE/LOCK/UNLOCK/NOTE/POINT/FORMAT - for files on `D1:`-`D4:`,
  cassette `C:`, the keyboard handler `K:` and line input),
  `atari400_gfx.lib` (graphics modes 0-11, PLOT/DRAWTO/FILL/LOCATE
  through the screen handler `S:` on IOCB 6 as Atari BASIC does it, and
  the playfield/background/player color shadow registers) and
  `atari400_hw.lib` (POKEY sound on voices 0-3 plus AUDCTL, joysticks,
  triggers, paddles and the console keys through the OS's shadow
  registers and CONSOL, the RTCLOK jiffy counter, and SIO sector
  read/write/status). Player/missile graphics, custom display lists,
  display-list/vertical-blank interrupts and the serial (R:) and printer
  (P:) handlers' XIO commands have no wrappers; the color, display-list
  and screen-memory addresses are exposed so a program can poke them
  itself. CIO takes the IOCB number times 16 in X: the wrappers load it
  with absolute `ldx` from a staging global (`ldxi` for the fixed IOCB 0)
  and read CIO's status back from Y with `sty`. `tests/run_atari400_rt_tests.sh`
  runs the library on `py65` against a model of CIO/SIO and the hardware
  registers (`tests/atari400_sim.py`), not a real Atari OS ROM. `--link
  --format=ssd` wraps the same linked bytes in a real Acorn DFS
  single-sided disc image instead, for the BBC Micro: link at
  `--base=6400` (`$1900`, `PAGE` on a Model B once the Disc Filing System
  is in use; a Master with HAZEL filing-system RAM starts user programs at
  `$0E00`, not modeled here; `examples/6502-bbc/`). `src/rt/bbc/` is an
  MOS-call runtime library built from the BBC Microcomputer Advanced User
  Guide, split into six objects so a program links only what it uses (the
  linker keeps every byte of every object, and a MODE 7 program has
  `$1900-$7BFF`): `bbc.lib` (`OSWRCH`/`OSASCI`/`OSNEWL`, the `MODE`/
  `COLOUR`/`GCOL`/`PLOT`/cursor VDU sequences, `OSRDCH` with its carry,
  a generic `OSBYTE` returning X, Y and carry, Escape set/clear/
  acknowledge/disable/poll, keyboard auto-repeat, buffer flushing,
  vertical sync, `OSCLI`), `bbc_vdu.lib` (`CLG`, bell, palette, text and
  graphics windows, graphics origin, user-defined characters, cursor on/
  off, VDU 4/5, printer, paged mode, VDU enable), `bbc_sys.lib` (`INKEY`
  with a time limit and negative-`INKEY` key tests, keyboard scans, OS
  version, input/output streams, cursor editing, VDU status, `OSHWM`/
  `HIMEM`, `POS`/`VPOS`, the character and `MODE` at the cursor, buffer
  insert/remove/count, FRED/JIM/SHEILA reads and writes, sound
  suppression, `ADVAL` channels, fire buttons and conversion control),
  `bbc_word.lib` (`OSWORD` 0-13: line input, the `TIME` clock and interval
  timer, I/O processor memory, `SOUND`, `ENVELOPE`, `POINT`, character
  definitions, palette read/write, graphics cursor positions),
  `bbc_file.lib` (`OSFIND`, `OSBGET`/`OSBPUT`, end-of-file, `OSFILE`
  save/load/info/delete and catalogue writes) and `bbc_args.lib`
  (`OSARGS` `PTR#`/`EXT#`/flush/filing system/command tail, `OSGBPB` 1-8).
  MOS takes a block or string address in X (low byte) and Y (high byte),
  which the assembler loads with `ldxi`/`ldyi_hi`; a run-time byte such as
  a file handle is loaded with absolute `ldx`/`ldy`, and results MOS
  returns in X or Y are stored with absolute `stx`/`sty` (real opcodes
  `$8E`/`$8C`). `OSARGS`'s zero-page control block is at `$70-$73`. The
  entry points the Advanced User Guide marks as not documented by Acorn
  (`NVWRCH`, `NVRDCH`, `GSINIT`, `GSREAD`, `OSEVEN`, `OSRDRM`, `OSBYTE`
  `&A0`) are not wrapped. `tests/run_bbc_rt_tests.sh` runs the library on
  `py65` against a model of the MOS calls (`tests/bbc_sim.py`), including
  MOS 1.20's vectored entry points and timer interrupt, not a real MOS
  ROM; rcc's frame storage at `$0200` overwrites MOS's page-2 vectors (see
  `docs/known-bugs.md`).
- **Apple ][** — `--target=6502` (or `--platform=6502-dos33`/`6502-prodos`)
  plus `src/rt/apple2/`, four objects built by its Makefile. `apple2.lib`
  (`apple2.h`) wraps the Monitor ROM's text output (COUT, COUT1, CROUT,
  CROUT1, PRBYTE, PRHEX, PRNTAX, PRBLNK, PRBL2, PRERR, BELL), keyboard and
  line input (RDKEY, RDCHAR, KEYIN, GETLN, GETLNZ, GETLN1, the prompt
  character), the text window and cursor (HOME, INIT, TABV, CH/CV, the
  WNDLFT/WNDWDTH/WNDTOP/WNDBTM window, CLREOL, CLREOP, SCROLL, SETINV,
  SETNORM, SETTXT, SETGR), the I/O hooks (SETKBD, INPORT, SETVID, OUTPORT),
  MOVE, VFY, cassette READ/WRITE and MONZ, lo-res graphics (CLRSCR, CLRTOP,
  SETCOL, NEXTCOL, PLOT, HLINE, VLINE, SCRN), Applesoft's hi-res routines
  (HGR, HGR2, clear, BKGND, HCOLOR= through Applesoft's color table, HPOSN,
  HPLOT, HGLIN, shape SCALE=, DRAW, XDRAW), and the soft switches (keyboard
  and strobe, push buttons, paddles via PREAD, annunciators, speaker, and the
  display's text/graphics, mixed, page and lo-/hi-res switches).
  `apple2_prodos.lib` (`apple2_prodos.h`) wraps every ProDOS 8 MLI command
  (CREATE, DESTROY, RENAME, SET/GET_FILE_INFO, ON_LINE, SET/GET_PREFIX,
  OPEN, NEWLINE, READ, WRITE, CLOSE, FLUSH, SET/GET_MARK, SET/GET_EOF,
  SET/GET_BUF, READ_BLOCK, WRITE_BLOCK, GET_TIME, ALLOC/DEALLOC_INTERRUPT,
  QUIT) and the system global page's DATE, TIME, LEVEL, MACHID, DEVNUM and
  KVERSION; it's a separate object because the linker keeps or drops whole
  objects, so a DOS 3.3 program linking only `apple2.lib` doesn't carry it.
  `basic_apple2.lib` and `pascal_apple2.lib` are the BASIC and Pascal
  frontends' PRINT/INPUT and write/read runtimes (`,` in PRINT tabs like
  Applesoft's). Left out: routines that only make sense inside the Monitor
  or Applesoft interpreters (the mini-assembler, disassembler, register
  save/restore, Applesoft's expression evaluator), routines that return
  their result only in X (GETLN's line length is found from the
  terminating carriage return instead), and
  80-column/IIe auxiliary-memory switches, which aren't on every Apple ][.
  An interrupt handler passed to ALLOC_INTERRUPT has to follow ProDOS's
  handler convention, so it can't be a C function. GETLN's buffer (`$0200`)
  is also the bottom of the frame stack, so the line-input wrappers save and
  restore that page; see `docs/known-bugs.md` for the remaining zero-page
  and frame-stack overlaps with the Monitor. `tests/run_apple2_rt_tests.sh`
  runs every function on py65 through `tests/apple2_sim.py`, which traps
  the ROM entry points (modeling what COUT, TABV, KEYIN, GETLN and MOVE do
  to memory), models the soft switches, and models the MLI over an
  in-memory ProDOS volume; `run_apple2_rom_wrapper_tests.sh`,
  `run_apple2_prodos_tests.sh` and `run_apple2_format_tests.sh` cover
  register staging, parameter-list layout and the `dos33`/`prodos`
  formats, and `examples/6502-dos33/` and `examples/basic-6502-dos33/` run
  on py65 with stub ROM routines.
  `--platform=6502-a2boot` (`--format=a2boot`) is a different shape entirely: a self-booting
  35-track disk image with no DOS 3.3/ProDOS filesystem at all - track 0, sector 0 is
  hand-generated 6502 machine code (`src/bootloader/apple2/Apple2BootSector.h`) that replays the
  Disk II controller's own GCR nibble protocol by hand to load the rest of the program off the
  raw disk and jump to it. v1 loads from track 0 only (at most 15*256 = 3,840 bytes; a bigger
  program is rejected, not truncated) - see `Apple2BootDisk.h`'s own header comment
  (`src/fileformat/apple2boot/`) for the exact container layout. The 342-nibble GCR decode this
  generates is this project's own best-effort reconstruction of the classic Apple 6-and-2
  algorithm, UNVERIFIED against real Disk II timing or a reference disassembly (see
  `Apple2BootSector.cpp`'s own header comment and `docs/known-bugs.md`), and there is no
  hardware/emulator boot test anywhere in this repo - `tests/apple2_sim.py` explicitly doesn't
  model the Disk II controller's `$C0E0-$C0EF` soft switches, so nothing here exercises the
  actual boot sequence end to end.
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
- **5200** — same 6502 instruction encoding and dialect as `6502` above, for the Atari 5200
  console. The 5200 BIOS owns zero page `$00-$18` (interrupt-mask, clock, attract and display
  shadows) and the RAM vectors at `$0200-$020B` (with further IRQ vector slots through `$021B`),
  and its VBLANK NMI runs every frame from the moment the cartridge starts, so `5200` moves
  the zero-page pseudo-registers to `$0020-$004F` and starts the frame stack at `$0300` (see
  `M6502Codegen.h`'s `Atari5200` comment), and gets its own machine ID
  (`kM6502Atari5200CoffMachine`) so `--link` rejects mixing it with plain `6502` objects.
  `--link --format=a5200` writes a bare 4K/8K/16K/32K cartridge image for `--base` `$B000`/
  `$A000`/`$8000`/`$4000`, ending at `$BFFF` with the BIOS's cartridge header in its last 24 bytes (see
  `src/fileformat/a5200/Atari5200RomFormat.h`). Globals are placed in that read-only image,
  so a store to one is lost on real hardware (see `docs/known-bugs.md`). `src/rt/atari5200/`
  has two objects. `atari5200.lib` covers GTIA colors (through the BIOS's color shadows, so the
  VBLANK handler keeps them), the bottom fire buttons, POKEY sound, the analog sticks (the
  PADDL0-7 shadows the VBLANK handler fills from each complete pot scan), the keypad
  (0-9, `*`, `#`, START, PAUSE, RESET) and top fire buttons of a selected controller, polled
  from POKEY's KBCODE/SKSTAT, plus the BIOS frame counter and attract-mode reset.
  `atari5200_text.lib` replaces the BIOS splash screen with a 40x24 ANTIC mode 2 text screen
  in the top 1K of RAM (`$3C00-$3FE1`), drawn with the BIOS's character set and printed through
  `atari5200_putc()`/`atari5200_puts()`. Both work only through the BIOS's shadows and
  polled registers: nothing installs an interrupt handler, so display list interrupts, POKEY
  timer IRQs and player/missile graphics aren't provided. `examples/6502-5200/` prints
  "HELLO, WORLD!" on that text screen. `tests/run_atari5200_tests.sh` checks the memory
  layout, the cartridge format and the cross-target link check;
  `tests/run_atari5200_rt_tests.sh` runs the library on py65 through
  `tests/atari5200_sim.py`, a model of the BIOS's start-up state and VBLANK handler and of the
  controller registers written from a disassembly of the BIOS, with the cartridge window
  read-only - not the real BIOS ROM or a full-system emulator.
- **Oric-1 / Oric Atmos** — `--target=6502`, no separate target, plus `src/rt/oric/`. Both
  models share the CPU, memory map, 6522 VIA, AY-3-8912 and ULA video, but their ROMs (v1.0
  and v1.1) put routines at different addresses, so the library never calls the ROM and
  reaches only hardware at fixed addresses, taken from the Oric Atmos manual (chapters 7 and
  11, appendices 1, 2 and 5), the Oric-1 48K schematic (Oric Products International drawing
  8NO130), the 6522 datasheet and the General Instrument AY-3-8910/8912 data manual. It is
  three objects: `oric.lib` (the 40x28 text screen at `$BB80`: character and attribute stores,
  strings, a cursor with wrap and scroll, plus constants for the ink, paper, character-set,
  inverse and video-mode attributes), `oric_hires.lib` (switching to and from the 240x200
  HIRES screen at `$A000` by moving both RAM character sets between `$B400` and `$9800` and
  storing the video-mode attribute in the last text cell, `$BFDF`; pixel set/clear/test, raw
  pattern and attribute bytes, and redefining characters in the active standard or alternate
  set) and `oric_via.lib` (AY register reads and writes through VIA port A with BC1/BDIR on
  CA2/CB2; tone, noise, mixer, volume and envelope helpers; the keyboard matrix - row on
  PB0-PB2, columns driven low through AY register 14, sense on PB3 - as single keys, whole
  rows or any key; the Centronics printer port with PB4 strobe and CA1 acknowledge; the
  cassette relay on PB6, cassette output on PB7 and the input edge flag on CB1). Every VIA/AY
  sequence runs between `sei` and `cli`, because the ROM's interrupt handler scans the
  keyboard through the same lines. Not covered: decoding a matrix position to a character
  (none of the sources gives the keyboard PCB's key layout), the cassette data format
  (defined only by the ROM's routines) and the Microdisc/Jasmin disk interfaces.
  `examples/6502-oric/` prints "HELLO, WORLD!" on the text screen. `tests/run_oric_rt_tests.sh`
  runs the library on py65 through `tests/oric_sim.py`, a model of the VIA and the AY bus
  protocol, keyboard matrix, printer and cassette lines wired to it, with an optional stand-in
  for the ROM's keyboard-scan interrupt - not the real ROM or a full-system emulator. rcc's
  zero-page and frame-stack placement overlaps the ROM's page 0 and page 2 (see
  `docs/known-bugs.md`).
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
- **w65816** — WDC 65C816, the Super Nintendo/Super Famicom's CPU, targeted via
  `--platform=w65816-snesrom` (or `--target=w65816 --format=raw`/`coff`/`elf`/`aout`/`objraw`).
  Closest sibling: `65c02` (the 65816 is a strict superset). The one target-wide decision every
  routine in `W65816Codegen.cpp` depends on: the entry sequence switches out of 6502-compatible
  emulation mode into native mode once, at startup (`clc`/`xce`), and clears the M/X status bits
  (`rep #0x30`) for a 16-bit accumulator and 16-bit X/Y permanently — every C `int`/pointer op is
  one native instruction, unlike the 65C02 backend's byte-paired sequences. A `char` access is
  narrowed to 8 bits via a `sep #0x20`/`rep #0x20` bracket (correctness-critical: a native
  16-bit access would otherwise touch the adjacent byte, including an adjacent hardware
  register).

  Assembler (`W65816Assembler.h`): the complete WDC 65C816 instruction set — all 256 defined
  opcodes (the 65816 has no reserved slots, unlike 6502/65C02) — every 65C02 mode plus the
  65816's own additions (direct-page indirect long, absolute long/24-bit, stack-relative,
  absolute indirect long, PEA/PEI/PER, PHB/PHD/PHK/PHX/PHY, PLB/PLD/PLX/PLY, REP/SEP, TCD/TDC/
  TCS/TSC/TXY/TYX, WDM, XBA, XCE, COP, BRL, JML/JSL, MVN/MVP). A 16-bit immediate (`ldai`) is a
  true single 2-byte operand (unlike M65C02's split `ldai`/`ldai_hi`), with an `i8` spelling for
  8-bit. The Rockwell 65C02 bit instructions (`rmb`/`smb`/`bbr`/`bbs`) are rejected — the 65816
  doesn't have them. A second, byte-free location counter (`rambase <addr>`/`label: ram <N>`)
  reserves WRAM separately from `org`'s ROM counter. `tests/w65816_assembler_test.cpp` checks
  every opcode produced exactly once, every addressing mode byte-exact, 24-bit bank-boundary
  encoding, object relocations and the 65C02-quirk rejections.

  Memory map: code/read-only data live in LoROM ROM at `$8000`-`$FFFF` of bank 0. Writable
  storage lives in WRAM, reachable with no bank switching only through the 8KB window LoROM
  hardwires into bank 0's low page (`$0000`-`$1FFF`) — globals and the software call-frame stack
  share that 8KB. The 7 pseudo-registers are plain compile-time equates (46 bytes,
  `$0000`-`$002D` — direct-page addressing can only take a constant, so this is the only way
  they can work). Every object's globals are placed right after via the `rambase`/`ram`
  mechanism and `GenericLinkerConfig::dataBaseAddress`, the same mechanism
  `Z80CartridgeLinker.cpp` already uses for `z80-sms`/`coleco`/`msx`. A nonzero-initialized
  global gets a ROM-resident copy, copied into WRAM once at startup via MVN; `const` globals/
  string literals stay in ROM, read directly; an uninitialized global is not explicitly zeroed
  (same simplification as `z80-sms`/`avr`/`stm8`/`pic16`/`pic18`).

  Calling convention: identical to `65c02`'s software call-frame design. No hardware multiply/
  divide (shift-and-add/repeated-subtraction, word- not byte-chunked for wide types). No
  `float`/`double`. Single bank only — this codegen never emits JSL/JML/absolute-long for its
  own code; a program needing more than one 32KB bank is out of scope.

  File format (`src/fileformat/snesrom/SnesRomFormat.h`, `--format=snesrom`): a minimal 32KB
  LoROM image, one bank, no bankswitching/SRAM. The documented header sits at `$FFC0`; checksum/
  complement is the documented 16-bit algorithm; every interrupt vector points at the entry
  point (safe since `snes.c` never enables NMI/IRQ). `tests/snesrom_format_test.cpp` covers a
  hand-computed example, the vector table, round-trip, size boundaries, malformed-input
  rejection.

  Runtime (`src/rt/snes/`, `snes.lib`): display setup, VRAM/CGRAM/OAM access (CPU or DMA),
  sprites, joypad auto-read, vblank by polling `$4212` (not NMI — avoids a second fixed-address
  interrupt handler the file-format writer can't be told about), hardware multiply/divide, ROM-
  speed/raw-APU-port access. Mode 7/windows/color-math/HDMA unwrapped; no SPC700/audio driver —
  a wholly separate coprocessor/instruction set.

  Example (`examples/w65816-snes/`): fills BG1 with a solid tile, cycles its color via joypad.
  No headless SNES emulator exists in this environment, so `tests/w65816_sim.py` — a from-
  scratch 65816 core covering exactly this backend's generated-instruction subset — stands in
  for `tests/run_tests.sh`, while the example's own `test` only checks the ROM's structural
  validity.
- **68000** — Motorola MC68000 assembly in standard Motorola syntax
  (`M68kAssembler.h`, which parses it itself rather than through the
  shared grammar). A whole-program `--format=raw` image (and a
  `--link`ed one, whose entry object the linker synthesizes) starts
  with a real two-longword reset vector table at address 0 (`dc.l`
  initial SSP `$100000`, `dc.l _start`), since chip-select/ROM decode on
  a real 68000 maps address 0 at reset and the CPU fetches its initial
  SSP/PC from there; `_start` also reloads `sp` explicitly (qemu's
  `-M none` board honors only the PC half of reset). The assembler
  implements the whole MC68000 instruction set: MOVE/MOVEA/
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
  run on `qemu-system-m68k -M none -cpu m68000`, loaded at address 0
  with no PC-forcing: the CPU's own reset exception starts them from
  the image's own vector table, exactly as on real 68000 silicon with
  no boot ROM, firmware, or OS of any kind.
- **68010** — Motorola MC68010, the full MC68000 instruction set above plus MOVE from CCR,
  RTD, MOVEC (SFC/DFC/USP/VBR, both directions), MOVES and BKPT (`M68kAssembler.h`'s `M68kCpu`
  parameter selects which set an `asm { }` block may use; `--target=68000` still rejects all
  five). Program layout, codegen and qemu execution (`-cpu m68010`, a genuinely separate core
  from `m68000`) are otherwise identical to `68000`'s entry above.
- **68010-sun2** — the Sun-2 workstation (Multibus, MC68010). Unlike every other target on this
  page, address 0 is never a reset-vector table here: it's permanently the PROM monitor's own
  `sunromvec` jump table (`src/rt/sun2/sun2.h`), which the monitor's hardware reset vector itself
  points into and which the Sun-2 Firmware Design Document says can never move. The monitor's
  `g <addr>` command starts a loaded program with a JSR (SR=`$2700`, every data/address register
  undefined), not a CPU reset, so `M68kCodegen.cpp`'s Sun2 entry sequence sets `sp` itself and
  returns to the monitor with `RTS` instead of looping in a `halt:` label. Programs link at
  `kSun2BaseAddress` (`$2000`) with a stack top of `kSun2StackTop` (`$100000`) - both a
  conservative pick documented as unverified against real hardware, not a value from the Sun-2
  Architecture Manual, which gives no load-address convention. `src/rt/sun2/sun2.c` provides
  console I/O (`sun2_getc`/`sun2_maygetc`/`sun2_putc`/`sun2_mayputc`) by calling through
  `sunromvec`'s fixed field offsets (`v_getchar`=`$14`, `v_mayget`=`$1c`, `v_putchar`=`$18`,
  `v_mayput`=`$20`) rather than the Zilog 8530 SCC directly, since the monitor's own
  initialization already maps and initializes the console before any program gets control. It
  also provides the Multibus implementation's monochrome bitmap (`sun2_fb_present`/
  `sun2_fb_addr`/`sun2_set_pixel`/`sun2_clear_pixel`/`sun2_fb_clear`, 1152x900 1bpp per the
  Architecture Manual) and framebuffer-terminal text output (`sun2_fwritechar`=`$50`,
  `sun2_fwritestr`=`$5c`, plus the monitor's own cursor position via `sun2_cursor_x`/
  `sun2_cursor_y`=`$40`/`$44`) - `sun2_fb_addr`'s offset (`$54`) is read directly (one
  dereference: that field's own value already is the framebuffer's address), while
  `sun2_fb_present`/`sun2_cursor_x`/`sun2_cursor_y` are pointers *to* those values and need one
  more dereference each - see `sun2.h`'s own comment on telling the two field shapes apart.
  Video Control Register access (interrupt/audio/copy-mode/display-enable) is deliberately not
  implemented: unlike the console and framebuffer, nothing in the sources consulted for this
  target confirms the monitor maps it into a loaded program's address space at all. Keyboard input
  (`sun2_initkey`/`sun2_getkey`=`$34`/`$30`, and the up/down translation-table selector and
  keyboard-ID byte via `sun2_keyboard_translation`/`sun2_keyboard_id`=`$38`/`$3c`) goes through
  the same `sunromvec` table; mouse input is deliberately not implemented, since the Firmware
  Design Document's own `sunromvec` field list has no mouse-specific entry anywhere in it (the
  keyboard and mouse share one Zilog 8530 SCC channel per the Architecture Manual, so mouse
  reports are presumably interleaved into the same serial stream using a protocol nothing read
  for this target documents). No verified Sun-2 emulator exists for this project
  (`docs/known-bugs.md`), so
  `tests/run_tests.sh --target=68010-sun2` and `tests/run_sun2_rt_tests.sh` only check that
  compiling, assembling and linking succeed and produce the expected bytes - never real
  execution.
- **68000-amiga** — the Commodore Amiga (plain MC68000). Unlike every other 68000-family target
  on this page, the linker output is never a flat image loaded at a fixed address: AmigaOS's
  `LoadSeg()` places the program's single hunk wherever free memory allows (`--format=hunk`,
  `src/fileformat/amigahunk/AmigaHunkFormat.h`), so every absolute reference the codegen emits
  (`jsr <label>`, `dc.l <label>`, `move.l #<label>,...`) needs a real runtime relocation record.
  `GenericLinkerConfig::positionIndependentRelocTypes` (opt-in, empty for every other target)
  makes `GenericLinker::merge()` record each one it patches into the linked `ObjectFile`'s own
  `relocatedOffsets`, and `AmigaHunkFormat`'s writer turns those into a `HUNK_RELOC32` block
  pointing at hunk 0 (the only hunk) - `LoadSeg()` adds the hunk's real address to each one once
  it knows it. `M68kCodegen.cpp`'s Amiga entry sequence has no reset-vector table and sets no
  stack pointer (unlike Plain or Sun2): AmigaDOS's own `RunCommand` already allocates this
  process a valid stack and enters the hunk's first byte with a JSR, so `_start` just `jsr
  fn_main` and `rts`, leaving `main`'s D0 result as this program's own DOS return code. `hunk` is
  link-output-only, the same group as `decb`/`cmd`/`prg` (`FileFormat.h`): there's no single-step
  whole-program compile the way `--format=raw` gives `68000`/`68010-sun2` - a program always
  compiles to `--format=coff` first and links separately (see `examples/68000-amiga/Makefile`).
  `src/rt/amiga/amiga.c` provides console output (`amiga_open_dos`/`amiga_close_dos`/
  `amiga_putchar`/`amiga_puts`) through `exec.library`'s and `dos.library`'s own fixed LVO
  (library vector offset) jump tables - `ExecBase` from the fixed absolute address `4` (set up
  by Kickstart before any program runs), then `OpenLibrary`/`CloseLibrary` (LVO `-552`/`-414`)
  and `dos.library`'s `Output`/`Write` (LVO `-60`/`-48`), each call following AmigaOS's own
  per-function register convention (never a stack-based C one) rather than the Zilog-style
  direct-hardware or PROM-jump-table approach other targets on this page use. This is
  deliberately not a full AmigaOS binding: unlike a single ROM/BIOS call table on an 8-bit
  machine, AmigaOS's API spans dozens of libraries and hundreds of version-dependent functions,
  with no single bounded "whole" to implement completely the way e.g. the C64's KERNAL has - see
  `docs/known-bugs.md` for what a wider runtime would need. No usable Amiga emulator exists for
  this project either (`docs/known-bugs.md`): QEMU has no Amiga machine model, and a real one
  (FS-UAE/WinUAE) needs a Kickstart ROM image this project can neither distribute nor install in
  CI, so `tests/run_tests.sh --target=68000-amiga` only checks that compiling, assembling and
  linking succeed and produce a well-formed executable - never real execution.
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
  function stores its address as an immediate, and the program layout is
  the same real two-longword reset vector table at address 0 that `68000`
  uses, since the DragonBall's chip-select A maps address 0 at reset just
  like a plain 68000's own reset-time ROM decode. `tests/isa/mc68328.txt` lists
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
- **msp430x** — TI MSP430X (the 20-bit extended-addressing variant of the 16-bit MSP430 core),
  assembled in process (`Msp430xAssembler.h`), as a bare flat binary loaded/entered at `$1000`
  that stops in a `JMP`-to-self loop (the core has no `HALT`); main's return value is in `R4`.
  The assembler covers the full MSP430/MSP430X instruction set from the MSP430x5xx/6xx Family
  User's Guide and the GNU binutils MSP430 opcode tables: every core double-operand
  (`MOV`/`ADD`/`ADDC`/`SUBC`/`SUB`/`CMP`/`DADD`/`BIT`/`BIC`/`BIS`/`XOR`/`AND`), single-operand
  (`RRC`/`SWPB`/`RRA`/`SXT`/`PUSH`/`CALL`/`RETI`), conditional/unconditional jump, and emulated
  (`ADC`/`DADC`/`DEC`/`DECD`/`INC`/`INCD`/`INV`/`RLA`/`RLC`/`SBC`/`SETC`/`SETN`/`SETZ`/`CLRC`/
  `CLRN`/`CLRZ`/`DINT`/`EINT`/`NOP`/`POP`/`RET`/`BR`/`TST`/`CLR`) instruction, every MSP430X
  extended double-/single-operand "X" form (`MOVX`/`ADDX`/.../`RRCX`/`RRAX`/`PUSHX`/`SWPBX`/
  `SXTX`/`RRUX` and their emulated counterparts `ADCX`/`CLRX`/.../`RLAX`/`RLCX`/`TSTX`/`POPX`)
  with the register-mode and non-register-mode extension words, `RPT #n`/`RPT Rn` (consumed by
  the very next register-mode MSP430X instruction), and the MSP430X address instructions
  (`MOVA`/`CMPA`/`ADDA`/`SUBA`/`BRA`/`CALLA`/`RETA`/`PUSHM`/`POPM`/`RRCM`/`RRAM`/`RLAM`/`RRUM`/
  `CLRA`/`TSTA`/`INCDA`/`DECDA`). Operands use TI assembler syntax — `Rn`, `@Rn`, `@Rn+`,
  `#expr`, `X(Rn)`, a bare symbol (symbolic/PC-relative) and `&expr` (absolute) — with `PC`/
  `SP`/`SR`/`CG1`/`CG2` accepted as aliases for `R0`-`R3`; reading `R2`/`R3` through a non-
  register addressing mode reads the hardware constant generator's value (0, 1, 2, 4, 8, -1)
  with no extra word, exactly as real MSP430 hardware does, since the assembler only has to
  encode the register number and addressing mode correctly for that to happen. Every X-suffixed
  mnemonic needs an explicit `.B`/`.W`/`.A` size suffix. `asm { }` blocks are checked by this
  assembler (not the shared grammar) and an error names the C source line.
  `tests/msp430x_assembler_test.cpp` checks exact encoded bytes across every addressing mode
  and instruction group. `int` is 16 bits; every value in flight lives in `R4`/`R5` (with `R6`
  for a computed address), `R7` is the frame pointer and `SP` (`R1`) the real hardware stack
  (`CALL`/`RET`). The MSP430 core has no multiply or divide instruction at all (a hardware
  multiplier is an optional memory-mapped peripheral this backend deliberately doesn't assume
  — see "What this doesn't do" below), so `*` calls a shift-add software routine
  (`msp430x_mul16`) and `/`/`%` call a binary long-division routine (`msp430x_udiv16`, wrapped
  by `msp430x_sdiv16` for signed operands), both always emitted into the generated program;
  `<<`/`>>` loop one bit at a time via `RLA`/`RLA`/`CLRC`+`RRC`/`RRA` (no variable-count
  hardware shift exists — `RLAM`/`RRUM`/`RRAM` only take a constant 1-4 count). A
  `long`/`long long` value is kept on the stack as 2/4 words, added/subtracted via real
  carry-propagating `ADD`/`ADDC`/`SUB`/`SUBC`; multiplying or dividing two of them isn't
  supported. The MSP430's own condition codes have no direct less-or-equal/greater-than test,
  so `<=`/`>` reduce to `<`/`>=` once equality is ruled out. `tests/run_tests.sh
  --target=msp430x` compiles (but, with no verified MSP430X simulator, doesn't execute) the
  shared C tests — see docs/known-bugs.md.

  What this doesn't do: no on-chip peripheral (clock system, GPIO, timers, USCI/eUSCI, ADC) is
  modeled, so no runtime library is provided for this target; a 20-bit relocatable address
  (`MOVA`/`CALLA`/`ADDA`/.../an X-suffixed `.A` instruction's immediate or absolute operand)
  that needs linker relocation only has its low 16 bits patched; the real MSP430/MSP430X
  interrupt vector table and low-power modes aren't modeled.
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
  `CP1610Assembler.h`), the CPU inside the Mattel Intellivision, as a bare
  processor: a flat image loaded and entered at word `$1000` that stops with
  `HLT`, `r0` holding main's result. The CPU is *word*-addressed (every
  memory location holds one 16-bit value; `char`/`short`/`int` are all
  one word, the same convention `pdp7`/`pdp10` use), with no
  indexed/displacement addressing mode (only Direct, `@Rn`, `@Rn+`,
  `@R6` stack access and Immediate), no multiply or divide instruction
  (`*`/`/`/`%` are software shift-and-add/shift-and-subtract loops — see
  `CP1610Codegen.cpp`'s `genMul()`/`genDivMod()`), no `OR` instruction
  (`|` is synthesized via De Morgan's law from `AND`/`COM`), and
  shift/rotate instructions that shift by 1 or 2 bits on `r0`-`r3` only.
  `r4` is the frame pointer, `r5` is `JSR`'s link register (every
  prologue starts with `PSHR r5`), `r6` is the hardware stack pointer
  and `PULR r7` is the return. The stack grows upward (`PSHR` writes then
  increments `r6`): arguments are pushed last to first, then the saved
  `r5` and `r4`, then the locals at `r4`..`r4+frameSize-1`; a
  `long`/`long long` argument is stored least significant word first. A
  computed call loads the return address into `r5` and writes the target
  into `r7`. `long`/`long long` multiply/divide isn't implemented (a
  deliberate scope cut, matching the Z8000/PDP-11 backends). Separate
  compilation links `--format=coff`/`elf`/`aout` objects with `--link`;
  J/JSR targets use their own relocation (the address is split across
  the instruction's two extension words).

  `make test` runs `tests/run_tests.sh --target=cp1610` on
  `tests/cp1610_sim.py`, a CP1610 simulator written for this project from
  MAME's `cp1610.cpp` instruction semantics (flags, decode, the J/JSR
  address encoding, `@R4`/`@R5` post-increment and the upward `@R6`
  stack), and `tests/run_cp1610_link_tests.sh` runs separately compiled
  programs linked from COFF and ELF objects on the same simulator.
- **cp1610-intv** — the Mattel Intellivision: `cp1610`'s code generator
  with a linker entry that sets the stack to `$02F0` (the 112 words of
  16-bit System RAM above BACKTAB, up to `$035F`) and an image based at
  `$5000`, the cartridge ROM address. `--format=intvbin`
  (`src/fileformat/intvbin/IntvBinFormat.h`) writes the plain `.bin`
  cartridge image (words low byte first, at most `$5000-$6FFF`). The image
  starts with code, not the EXEC's cartridge header, and globals are
  placed in the cartridge ROM, so programs run on the simulator but not
  yet on a console (both in `docs/known-bugs.md`).

  `src/rt/intv/` drives the hardware through its memory-mapped
  registers, never the EXEC ROM. Addresses and bit layouts come from
  Joe Zbiciak's SDK-1600 `gimini.asm` hardware definitions and MAME's
  STIC/Intellivision/AY-3-8914 drivers, which agree on every field used,
  with the Intellivision wiki confirming addresses and the GROM, picture
  and controller encodings. It covers:
  - STIC display control: color stack and border colors, display
    enable, Color Stack vs Foreground/Background mode select (`$0021`
    read/write), horizontal/vertical delay and edge masking.
  - BACKTAB (20x12 at `$0200`): raw pokes and fills, Color Stack words for
    GROM and GRAM cards (with the color-stack advance bit), Colored
    Squares words, Foreground/Background words, and `intv_print()` for
    ASCII text from the GROM font.
  - MOBs 0-7: X/Y/attribute registers with their size, flip, visibility,
    collision and priority flags, attribute words for GROM/GRAM cards in
    any of the 16 colors, and reading/clearing the collision latches.
  - GRAM card definition (64 cards at `$3800`, 8 row bytes each).
  - The AY-3-8914 PSG at `$01F0`: raw registers, tone periods, volumes and
    envelope select, the mixer (always leaving the I/O ports as inputs),
    noise period, envelope period/shape and silencing.
  - The hand controllers through PSG ports R14 (right) and R15 (left),
    returned as the inverted bit pattern.

  STIC registers and GRAM only accept writes while the display is off
  or during the VBlank windows after each VBlank interrupt; the library
  has no interrupt handler, so programs set them up before
  `intv_enable_display()`. Not covered: decoding controller bit
  patterns into keys and disc directions (the wiki gives that table only
  as an image), the ECS's second PSG, the Intellivoice and EXEC services.
  `tests/run_intv_rt_tests.sh` runs `tests/intv/*.c` against `intv.lib`
  on `tests/cp1610_sim.py --machine=intv`, which models the STIC
  registers (read-back masks, mode select, collision latches), 8-bit
  Scratchpad RAM, the PSG's 8-bit registers and controller ports, System
  RAM and GRAM, and stops on a write to ROM or unmapped memory; the tests
  check return values and the words written. `examples/cp1610-intv`'s
  `make test` runs its cartridge the same way.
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
- **IMSAI 8080** — `--target=8080` plus `src/rt/imsai/`'s runtime
  library (`imsai.h`/`imsai.c`), covering the two pieces of standard
  IMSAI hardware with fixed addresses, both reached via `IN`/`OUT`:
  - The SIO-2 serial board (IMSAI SIO 2-2 manual), at base address `$00`,
    the one the manual calls normal: two Intel 8251 USARTs, channel A
    (the console) at data `$02` / control-status `$03` and channel B at
    `$04`/`$05`, plus the board's own control port at `$08` (interrupt
    enables and carrier-detect output written; carrier-detect and CTS
    inputs read). For each channel the library has raw status, data and
    control access, an `init` that puts the 8251 back into its
    expecting-a-mode-byte state from any state (three `0` bytes, then the
    internal-reset command) before writing a mode and a command byte,
    error reporting and clearing (the 8251 clears PE/OE/FE through the
    command register's ER bit, so the library remembers the last command
    byte), and busy-waiting `putc`/`puts`/`getc` plus `kbhit`. The 8251
    numbers its ready bits the other way round from the Altair 2SIO's 6850
    ACIA above (bit 0 is transmit-ready, bit 1 is receive-ready). Baud
    rate is jumper-selected on the board, which clocks the 8251 at 16
    times that rate, so asynchronous modes use the x16 factor;
    `IMSAI_SIO_MODE_DEFAULT`/`IMSAI_SIO_COMMAND_DEFAULT` are the mode
    (x16, 7 data bits, no parity, 2 stop bits) and command bytes from the
    manual's own sample program. A program started without a monitor or
    BIOS that already programmed the 8251 must call `imsai_sio_init()`
    first.
  - The CP-A front panel at port `$FF`: `imsai_sense_switches()` reads the
    programmed-input switches (address switches A8-A15) and
    `imsai_set_lights()` drives the eight programmed-output LEDs,
    complementing the pattern because the hardware lights an LED for a 0
    bit.

  The rest of the S-100 bus (disk controllers, video, memory boards) has
  no single fixed address, the same caveat as Altair 8800 above, so the
  library leaves it out, and there is no native file/disk format either.
  `tests/run_imsai_rt_tests.sh` checks every function's exact port traffic
  on `z80-python` with `read_port`/`write_port` callbacks, and, when
  z80pack's `imsaisim` (a real 8080 core with its own SIO-2 and front-panel
  model) is on `PATH` or named by `$IMSAISIM`, also runs console output,
  input, `kbhit`, sense switches and the board status port on it;
  imsaisim ignores 8251 mode/command bytes and shows the lights only on
  its graphical front panel, so those are checked on `z80-python` alone.
  `examples/8080-imsai/test.py` runs the example the same way as plain
  `8080` above.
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
  `src/linker/factory/ColecoLinkerFactory.cpp` and written out via
  `--format=colecorom` (see `docs/using.md`'s own `--format` row and
  `src/fileformat/colecorom/ColecoRomFormat.h`).

  `src/rt/trs80/` is a TRS-80 Model I/III runtime that touches only hardware the two machines
  share, never a ROM entry point (the same logical ROM routine sits at different addresses on
  the two models): 64x16 text output straight into video RAM (`$3C00`-`$3FFF`) with clear,
  positioned and cursor-tracked printing, scrolling and newline; 128x48 block-graphics
  set/reset/point on the same video RAM (a cell with bit 7 set and bit 6 clear, bits 0-5
  lighting its 2x3 blocks top-left to bottom-right); the keyboard matrix (`$3800`-`$38FF`) as raw
  rows, an any-key test, a SHIFT test, a keycap-legend ASCII decode and a wait-for-key; and the
  cassette output latch (port `$FF` bits 0-1), the only one-bit sound output either machine has.
  The keyboard layout and SHIFT wiring come from the keyboard schematics in Radio Shack's TRS-80
  Micro Computer Technical Reference Handbook (Model I) and the Model III Technical Reference
  Manual (Figure 10), which show the same matrix on both machines except that the Model III puts
  the right SHIFT key on row 7 bit 1 instead of wiring both to bit 0. Codes for the non-printing
  keys (BREAK 1, LEFT 8, RIGHT 9, DOWN 10, ENTER 13, CLEAR 31, UP 91) follow the Level II BASIC
  Reference Manual's Appendix C. The graphics bit layout comes from the Model I schematic's Z8
  graphics multiplexer; port `$FF` comes from both technical manuals. Not covered: cassette
  load/save (a software-timed 500/1500-baud encoding whose timing depends on each model's CPU
  clock), tone generation for the same reason, 32-column mode and the cassette motor (port `$FF`
  bits 2-3 on a Model I but port `$EC` on a Model III), the Model III's 1500-baud cassette
  interrupts, RS-232 and real-time clock, and disk I/O (the Expansion Interface on a Model I,
  ports `$F0`-`$F4` on a Model III, normally reached through TRSDOS/LDOS). `make test` runs
  `tests/run_trs80_rt_tests.sh`, which executes every function on z80-python, with poked
  keyboard-matrix bytes and a port-write callback standing in for the hardware.

  `--format=trs80m1boot`/`trs80m3boot` (`--target=z80`, link-output only) write a self-booting
  TRS-80 floppy disk image with no TRSDOS/LDOS/NEWDOS filesystem at all:
  `src/bootloader/trs80/Trs80BootSector.cpp` generates the 256-byte boot sector the real ROM
  loads and runs on its own - at `$4200` on a Model I (track 0, sector 0), `$4300` on a Model III
  (track 0, sector 1; a Model III's own ROM boots from sector 1, not sector 0) - which then reads
  the rest of the linked program directly off the disk through the floppy disk controller (
  memory-mapped WD1771 at `$37E1`/`$37EC`-`$37EF` on a Model I; port-mapped WD1793 at
  `$F0`-`$F4` on a Model III) and jumps into it. Both models' controller is a WD179x-family chip,
  software-compatible for the three commands this uses - Restore (`$0B`), Read Sector (`$88`) and
  Force Interrupt (`$D0`) - with status bit 0 BUSY and bit 1 DRQ on both; Restore (seek to track
  0, the only track this format ever reads) stands in for a Seek, since v1 scope never steps to
  another track. `src/fileformat/trs80boot/Trs80BootDisk.h` writes the single-sided,
  single-density, 35-track/10-sector/256-byte-sector image this boots from (89,600 bytes);
  track 0 is this format's only usable program space, 2,304 bytes on a Model I (sectors 1-9),
  2,048 bytes on a Model III (sectors 2-9 - sector 0 is left unused rather than reused). The
  program's own `--base` must start right after the boot sector's own 256 bytes (`$4300` on a
  Model I, `$4400` on a Model III), since the boot sector is still running while it copies the
  program in; a `--base` inside that range is rejected. See `examples/z80-trs80m1boot` and
  `examples/z80-trs80m3boot`, and `docs/known-bugs.md` for this floppy-controller protocol's own
  unverified status - reconstructed from two real DOS boot-sector disassemblies, not a datasheet
  or a running machine/emulator.

  The cartridge header and entry sequence (`src/codegen/z80/Z80ColecoEntry.h`)
  follow the BIOS's own "OS 7'" listing as reproduced in the ColecoVision
  Coding Guide: test bytes `$AA,$55` at `$8000` (so the BIOS shows its logo
  screen first), four BIOS-only table pointers left 0, the START_GAME
  pointer at `$800A`, `ret`/`reti`/`retn` stubs in the RST, maskable-interrupt
  and NMI soft vectors (`$800C`-`$8023`), and a fixed `RCC/C PROGRAM/2026`
  GAME_NAME string at `$8024` for the logo screen. `_start` points SP at
  `$7400`, clears all of RAM, copies initialized globals into place and
  calls `main`.

  The console has 1KB of RAM (`$7000`-`$73FF`, mirrored through
  `$6000`-`$7FFF`) and runs the cartridge from ROM, so this target uses
  `Z80Codegen::Variant::Coleco`: every writable global and every shared
  scratch cell (`ac`, `ptr`, the wide-arithmetic `w*` cells, ...) is reserved
  in RAM with the assembler's `ram` directive (see
  `src/codegen/z80/Z80Assembler.h`) and placed by the linker from `$7000`
  upward, while code, string literals and `const` globals stay in ROM. A
  global with a nonzero initializer keeps a ROM copy that the object's
  `__ram_init` routine copies into RAM before `main`. Globals may use RAM up
  to `$72FF`; a link needing more fails with an error, leaving at least 256
  bytes for the stack. Writing to a string literal has no effect, as on the
  real machine.

  `src/rt/coleco/` reaches the TMS9928A VDP, both controllers and the
  SN76489 through `IN`/`OUT` in `asm{}` blocks, in four objects:
  `coleco.lib` (port primitives, VDP register/VRAM access including block
  copy/fill, display on/off, backdrop color, frame wait, Graphics Mode I
  setup and name-table text), `coleco_video.lib` (Graphics Mode I tile
  colors and patterns, the 32 hardware sprites - position, pattern, color,
  early clock, list end, 8x8/16x16 size and magnification - and Graphics
  Mode II as a 256x192 bitmap with per-row colors), `coleco_input.lib`
  (decoded joystick directions and both fire buttons, and the keypad
  decoded to 0-9/`*`/`#`) and `coleco_sound.lib` (tone period, Hz-to-period
  conversion, attenuation and noise control for the SN76489). VDP register
  bits follow the TMS9918A/9928A data sheet; the keypad codes match both
  the BIOS's own DEC_KBD_TBL and MAME's ColecoVision hand-controller
  model, and the joystick bits (up/right/down/left in bits 0-3, fire in
  bit 6, all active low) follow MAME. The BIOS state the text functions
  build on is taken from the same OS 7' listing: its logo screen leaves
  Graphics Mode I with the name table at `$1800`, the color table at
  `$2000`, the pattern table at `$0000` holding its font (tiles `$20`-`$7C`
  match ASCII), and the sprite tables at `$1B00`/`$3800` - but with the
  display blanked, so a program enables it (`coleco_vdp_init_text_mode()`
  or `coleco_display_on()`) before its output is visible. The library
  never enables the VDP's frame interrupt (the console's NMI). There is
  no ColecoVision BIOS image or emulator in CI: `tests/run_coleco_rt_tests.sh`
  and `examples/z80-coleco` run on `tests/coleco_sim.py`, a model of the
  memory map (ROM writes are ignored and counted), VDP, sound chip and
  controllers around z80-python's Z80 core, starting each cartridge
  through its START_GAME pointer.
- **z180** — the Zilog Z180/HD64180, a processor-only target with no `z180-<machine>` variant,
  no runtime library and no native file format yet (`--format` offers only `raw`/`coff`/`elf`/
  `aout`, the plain containers, via `Z180LinkerFactory.cpp`). `Z180Codegen.h`/`.cpp` is `z80`'s own
  codegen copied unchanged except for this (no cartridge-variant RAM/ROM handling - see its header
  comment): the Z180 is register- and instruction-compatible with the Z80 (same registers, flags,
  C ABI, addressing, `int` width, base address `$8000`), so its C-language behavior is identical
  to `z80`'s own entry above. `Z180Assembler.h` assembles the same documented Z80 instruction set
  (same bracket-for-memory syntax) plus the Z180's own 13 mnemonics for its on-chip MMU/DMA/timer/
  serial peripherals, encoded in the `ED` page the Z80 leaves unused for them: `IN0 r,(n)`/
  `OUT0 (n),r` (r = B/C/D/E/H/L/A, no `(HL)` form); `TST r`/`TST (HL)`/`TST n`; `TSTIO n`; `SLP`;
  `MLT BC`/`DE`/`HL`/`SP` (unsigned 8x8→16 multiply of a register pair's high byte by its low
  byte); and `OTIM`/`OTIMR`/`OTDM`/`OTDMR` (OTIR/OTDR's fixed-timing-state cousins). Unlike the Z80
  assembler, this one implements none of the Z80's undocumented opcodes - no `IXH`/`IXL`/`IYH`/
  `IYL` halves, no `SLL`, no `IN F,(C)`/`OUT (C),0` - since real Z180 silicon doesn't either.
  `LEA`/`PEA`/`STMIX`/`RSMIX`/`MULTU`/`DIVU`/`LDW`/`EXTS`/`LDCTL` (Z280/eZ80 additions) stay
  rejected, as do the Z180's own 13 mnemonics when assembling for plain `--target=z80`.
  Predefines both `__Z180__` and `__Z80__` (object/ABI-compatible, so `#ifdef __Z80__` code builds
  unmodified here too - the same reasoning every `z80-<machine>` target already uses to define
  `__Z80__` alongside its own machine macro). `tests/z180_assembler_test.cpp` reuses
  `tests/isa/z80.txt`'s manifest for the inherited instruction set (every entry but the ones
  specific to an undocumented Z80 opcode or one of the Z180's own mnemonics) and adds dedicated
  byte-exact checks for the 13 new mnemonics and the Z280/eZ80/undocumented-opcode rejections.
  No verified Z180/HD64180 emulator exists for this project - `z80-python` (the Z80 core
  `tests/run_tests.sh --target=z80` runs programs on) has no Z180 mode at all - so
  `tests/run_tests.sh --target=z180` only compiles and assembles the shared `tests/*.c` suite;
  see `docs/known-bugs.md`.
- **z80-msx** — the `z80` backend in its MSX cartridge variant, linked
  by `src/linker/factory/MsxLinkerFactory.cpp` and written out with
  `--format=msxrom` (see `src/fileformat/msxrom/MsxRomFormat.h`). The
  image starts at `$4000` with the cartridge header the BIOS looks for
  during its slot scan (`"AB"` and an INIT vector, see
  `src/codegen/z80/Z80MsxEntry.h`). The BIOS calls INIT with its own ROM
  still in page 0, so the program reaches it with plain `call`s. The entry
  sequence sets SP to `$F380`, the bottom of the BIOS work area, clears RAM
  from `$C000` up to it, copies each initialized global into RAM and calls
  `main`. Code, string literals and `const` data stay in the cartridge;
  every writable global and the compiler's scratch cells are placed in
  page 3 RAM from `$C000` (present on every MSX, since the BIOS work area
  lives there), and a program whose globals would pass `$F000` fails to
  link. This is the layout the MSX2 Technical Handbook allows stand-alone
  cartridge software (RAM below `$F380`); a cartridge started this way
  owns the machine, so disk drives are not available to it.
  `src/rt/msx/` wraps the MSX1 MAIN-ROM BIOS entry points, with addresses
  and register conventions from the MSX2 Technical Handbook's BIOS listing
  (Appendix 1), cross-checked against the MSX Red Book: console text
  (CHPUT, CHGET, CHSNS, KILBUF, CLS, POSIT, BEEP, BREAKX, INIFNK, DSPFNK,
  ERAFNK), keyboard matrix rows (SNSMAT), joystick and cursor-key
  directions (GTSTCK, with `MSX_STICK_*` codes 0-8 clockwise from up, the
  values of BASIC's `STICK()`), triggers (GTTRIG), paddles (GTPDL) and
  touch pads (GTPAD), the VDP (WRTVDP, RDVDP, WRTVRM, RDVRM, FILVRM,
  LDIRVM, LDIRMV, DISSCR, ENASCR, CHGMOD, INITXT, INIT32, INIGRP, INIMLT,
  CHGCLR through FORCLR/BAKCLR/BDRCLR, GRPPRT), sprites (CLRSPR, CALPAT,
  CALATR, GSPSIZ), the PSG (WRTPSG, RDPSG, GICINI, CHGSND), the printer
  (LPTOUT, LPTSTT), the cassette (TAPION, TAPIN, TAPIOF, TAPOON, TAPOUT,
  TAPOOF, STMOTR), and system services (CHGCAP, RSLREG, RDSLT, WRSLT and
  the JIFFY counter). Not wrapped: the BASIC interpreter's own helpers
  (SYNCHR, CHRGTR, GETYPR, CALBAS, OUTDO, ISFLIO, FNKSB, TOTEXT, CNVCHR,
  STRTMS), routines that report errors by jumping into BASIC (OUTDLP),
  line input (PINLIN/INLIN/QINLIN: the Handbook and the Red Book disagree
  on where the returned text starts, and neither says how it ends),
  routines that switch the slot under the running cartridge (WSLREG,
  ENASLT, CALSLT, CALLF), the reset and interrupt entries (CHKRAM, INITIO,
  KEYINT, NMI), SETRD/SETWRT (only useful with direct VDP port I/O;
  FILVRM/LDIRVM/LDIRMV cover block transfers), and disk access (PHYDIO
  needs the disk ROM's own initialization, which a cartridge started from
  INIT may run before). There is no MSX BIOS ROM or emulator in CI:
  `tests/run_msx_rt_tests.sh` and `examples/z80-msx` run on
  `tests/msx_sim.py`, a model of the memory map (writes below `$C000` are
  ignored and counted) around z80-python's Z80 core that starts each
  cartridge from its INIT vector and stands in for each BIOS routine with
  its documented register interface and effect, so the tests check the
  calls a program makes, not a real BIOS's output.
- **z80-msx2** — a separate `--target` for MSX2, same backend/cartridge convention as `z80-msx`
  (`src/linker/factory/MsxLinkerFactory.cpp`'s `makeMsx2Linker()` writes the same `"AB"`
  signature/INIT vector header, but keeps globals in the cartridge image - see
  `docs/known-bugs.md`) and the same `--format=msxrom`. `src/rt/msx2/`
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
  `z80-coleco`'s/`z80-sms`'s own VDP primitives use), the SN76489 sound chip (`$20`, a
  single write port), and the seven-row keyboard matrix (`$30`-`$36`, one row per port, read
  through `IN A,(C)` since the port number is a runtime value, not a literal - see
  `sordm5_keyboard_row()`'s own header comment) - is port-mapped, reached the same
  "stage one byte through a global, `IN`/`OUT` immediately around it" way `coleco.c`'s own
  primitives are (see that file's own header comment for why a C expression can't name a port
  directly). Deliberately not covered, since there is no byte-identical ROM/BIOS to verify
  against: any text/tile output (no Sord technical
  manual bundled here confirms what VDP mode/font, if any, the monitor leaves set up before
  jumping to `$2000`, unlike `z80-coleco`'s documented BIOS state), the Centronics printer port
  (`$40`) and the i8255 PPI (`$70`-`$73`) behind it, and the cassette interface (`$50`) - none of
  their handshake protocols are described in any source consulted. `tests/run_sordm5_rt_tests.sh`
  and `examples/z80-sordm5/test.py` both run against an independent Z80 core (`z80-python`) with
  a small synthetic VDP/sound/keyboard model standing in for the real chips.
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
- **z80-lynx** — a separate `--target` (same shape as `z80-coleco`/`z80-msx`/`z80-kaypro`/
  `z80-sordm5`/`z80-mtx`): the Camputers Lynx (48K/96K models - not the Atari Lynx handheld), a
  Z80/6845/6-bit-DAC British home computer. Its own memory-paging hardware (port `$7F`) switches
  eight independent 8K windows between ROM and several banks of RAM, including video RAM, through
  bank-selection arithmetic confirmed from MAME's own machine driver
  (`src/mame/camputers/camplynx.cpp`'s `port7f_w()`) but not attempted to decode in full here -
  only its own confirmed power-on-reset resolution (one contiguous, read/write 32KB RAM window at
  `$6000`-`$DFFF`, reached with no write to that register at all) is used. `LynxLinkerFactory.cpp`'s
  `makeLynxLinker()` links there accordingly, and sets SP to `$E000` - one past the top of that
  window. `--format=raw` (the only format this target offers, like `z80-mtx`/`z80-sordm5`; see
  `docs/using.md`'s own `--format` row) already writes exactly that flat image - there's no
  byte-exact native Lynx tape/disk container documented in any source consulted. Port numbers
  come from that same MAME driver's `lynx48k_io` address map; there is no Camputers-published
  technical reference bundled with this project to cross-check them against - the same situation
  `z80-mtx`'s own entry above describes for the Memotech MTX.

  Every piece of hardware `src/rt/lynx/` touches - the Motorola 6845 CRTC (an address/status port,
  `$86`, and a data port, `$87`, the same two-port shape every 6845 host uses), the sound DAC
  (`$84`, a single write port, 6 bits wide), and the 10-line keyboard matrix (`$080`/`$180`/
  `$280`/.../`$980`, one port per line, read through `IN A,(C)` with an explicit, zeroed-out upper
  address byte rather than `IN A,(n)`'s literal form, since these ports decode only their own low
  12 bits and `IN A,(n)` otherwise leaves whatever was last in `A` riding along on the upper
  address byte) - is port-mapped, reached the same "stage one byte through a global, `IN`/`OUT`
  immediately around it" way `coleco.c`'s own primitives are. Deliberately not covered, for the
  same "no byte-identical ROM/BIOS to verify against" reason `z80-mtx`'s own entry gives: any
  video RAM write primitive or default CRTC register table (see `src/rt/lynx/lynx.h`'s own header
  comment for why banking and CRTC timing are both left unresolved), and a symbolic keymap (MAME's
  own `INPUT_PORTS_START(lynx48k)` block has the real per-bit key assignments, but transcribing
  all ten lines wasn't done here - `lynx_kbd_line()` returns each line's raw matrix byte instead).
  `tests/run_lynx_rt_tests.sh` and `examples/z80-lynx/test.py` both run against an independent
  Z80 core (`z80-python`) with a small synthetic CRTC/DAC/keyboard model standing in for the real
  chips, the same "no real hardware to test against" situation `z80-mtx`'s own entry describes.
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
- **z80-sms** — a separate `--target` (same shape as `z80-gamegear`)
  for the Sega Master System, linked at `$0000` and written with
  `--format=sms` (the real 16-byte "TMR SEGA" header - signature, a
  checksum, and the `$4` SMS Export region nibble with a size code - at
  whichever of the three offsets smspower.org's ROM Header page documents,
  `$1ff0`/`$3ff0`/`$7ff0` for an 8/16/32 KiB image; see
  `src/fileformat/smsrom/SmsRomFormat.h`). Plain `z80` does not offer
  `sms`. The Master System has the Game Gear's memory map (SMS Power!,
  "Memory map": cartridge ROM at `$0000`-`$BFFF`, 8KB of RAM at
  `$C000`-`$DFFF` mirrored at `$E000`-`$FFFF`), so
  `Z80Codegen::Variant::Sms` keeps every writable global and scratch cell
  in that RAM and `SmsLinkerFactory.cpp` places them from `$C000` with
  `makeZ80CartridgeLinker()`, failing the link once they would pass
  `$DC00`. The entry sequence is `src/codegen/z80/Z80SegaEntry.h`'s (see
  `z80-gamegear` below), except that the NMI handler at `$0066`, which the
  Pause button triggers (SMS Power!, "Pause button"), increments a
  one-byte counter in RAM before its `retn`. `src/rt/sms/` covers: raw VDP
  port access and Mode 4 setup (`sms_vdp_init()`: name table at `$3800`,
  sprite attribute table at `$3F00`, VRAM and CRAM cleared), VDP
  registers with a shadow copy (display on/off, sprite size, scroll,
  left-column blanking, backdrop), the 32-entry `%00BBGGRR` CRAM palette,
  tile patterns and name table entries with flip/palette/priority flags,
  sprites, VRAM block write/fill, the status register, vertical-blank
  polling and frame waits, the V/H counters; both joypads decoded to
  `SMS_*` button bits, the Reset button, Pause presses (from the NMI
  counter), the I/O control port `$3F` and region detection through the
  TH lines; and the SN76489 (tone periods, a frequency-to-period helper
  for the NTSC 3579545 Hz clock, attenuation, noise, all-off) - each cited
  in `sms.h`'s header comment to Charles MacDonald's VDP documentation
  and SMS Power!'s palette, peripheral-port, region-detection,
  Pause-button and SN76489 pages. Not covered: text output (no BIOS font;
  a program loads its own tile patterns), interrupt-driven code (the IM 1
  handler only acknowledges the VDP and returns; the C subset has no way
  to write an interrupt handler), the memory control port `$3E` (it
  enables and disables the cartridge, BIOS and RAM a running program
  depends on), the light phaser and other TH/TR peripherals, the YM2413
  FM unit, and mapper bank switching (images are at most 32 KiB).
  `tests/run_sms_rt_tests.sh` and `examples/z80-sms` run on
  `tests/sms_sim.py`, a model of the Master System's memory map (ROM
  writes are counted and fail the test), VDP with its 32-byte CRAM,
  SN76489, I/O control port and TH lines, controller ports and the Pause
  NMI on `z80-python`.
- **z80-gamegear** — a separate `--target` (same shape as `z80-coleco`)
  for the Sega Game Gear, linked at `$0000` and written with
  `--format=gg` (the same "TMR SEGA" header as `sms`, with the `$6` GG
  Export region nibble). The console's memory map (SMS Power!, "Memory
  map") puts cartridge ROM at `$0000`-`$BFFF` and 8KB of RAM at
  `$C000`-`$DFFF`, so `Z80Codegen::Variant::GameGear` keeps every
  writable global and scratch cell in that RAM, and the linker
  (`GameGearLinkerFactory.cpp`, built on `Z80CartridgeLinker.h`'s
  `makeZ80CartridgeLinker()`, which `z80-coleco` also uses) places them
  from `$C000`, with a link error once they would pass `$DC00`. The entry
  sequence at `$0000` (`src/codegen/z80/Z80SegaEntry.h`) runs `di`/`im 1`,
  has an IM 1 handler at `$0038` that reads the VDP status port and
  returns and a `retn` NMI handler at `$0066`, points SP at `$DFF0`
  (below the RAM behind the mapper registers' `$FFFC`-`$FFFF` mirror),
  clears RAM, copies initialized globals into it and calls `main`. Only
  images up to 32 KiB are written, so no mapper bank switching is
  needed. `src/rt/gamegear/` covers: raw VDP port access and Mode 4
  setup (`gg_vdp_init()`: name table at `$3800`, sprite attribute table
  at `$3F00`, VRAM and CRAM cleared), VDP registers with a shadow copy
  (display on/off, sprite size, scroll, backdrop), the 32-entry 12-bit
  CRAM palette, tile patterns and name table entries with flip/palette/
  priority flags, sprites, VRAM block write/fill, the status register,
  vertical-blank polling and frame waits, the V/H counters; the
  controller port, Start button and region bit of port `$00`; and the
  SN76489 (tone periods, a frequency-to-period helper for the 3579545 Hz
  clock, attenuation, noise, all-off) plus the Game Gear stereo register
  at port `$06` - each cited in `gamegear.h`'s header comment to Charles
  MacDonald's VDP documentation and SMS Power!'s peripheral-port,
  region-detection, SN76489 and Game Gear stereo pages. Not covered:
  text output (no BIOS font; a program loads its own tile patterns),
  interrupt-driven code (the entry sequence's handlers only acknowledge
  and return), the Gear-to-Gear link port (`$01`-`$05`, whose bit
  layout no source consulted documents), and mapper bank switching.
  `tests/run_gamegear_rt_tests.sh` and `examples/z80-gamegear` run on
  `tests/gamegear_sim.py`, a model of the Game Gear's memory map (ROM
  writes are counted and fail the test), VDP with its latched CRAM,
  SN76489, stereo register and input ports on `z80-python`.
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
  hardware the ROM's own system variables have no part in. The ULA port
  `$FE`: border color, MIC and speaker bits through one shadow byte
  (output bits can't be read back; the shadow starts at border 7, the
  color the snapshot header sets), the keyboard's 8 half-rows, and a
  single untimed read of the EAR input (bit 6). Every port read uses
  `IN A,(n)` with the upper address byte preloaded into A, since a real
  Z80's `IN A,(n)`/`OUT (n),A` put that register on the address bus's
  upper byte. The optional Kempston joystick interface (port `$1F`,
  active-high right/left/down/up/fire bits) is read raw and returns
  floating-bus data on a machine without one; a Sinclair Interface 2
  joystick reads as keyboard half-rows 3 and 4. The screen's two
  memory-mapped regions are read and written with plain loads/stores:
  attribute memory (`$5800`-`$5AFF`) and the pixel bitmap
  (`$4000`-`$57FF`, using the real, non-linear ZX Spectrum screen
  address formula computed with shifts/masks). The program starts with
  interrupts disabled (the header's IFF2 is clear) and the runtime never
  enables them: the ROM's interrupt-mode-1 handler at `$0038` addresses
  system variables through IY, which neither the snapshot nor this
  backend sets up, so frame-interrupt waits are not offered. Also not
  covered: the ROM's print routine (`RST $16`, needs real
  system-variable state this project doesn't fake), beeper tone/pitch
  generation and tape-signal decoding (both need a precisely
  cycle-timed loop, the same "racing the beam" problem
  `atari2600`/`2a03` describe), reading back the border color (no
  readable register; the ROM's BORDCR copy is never initialized), and
  the AY-3-8912 sound chip (128K models only; the 48K machine has just
  the beeper).
- **amstrad cpc** — like `z80-coleco`/`zx spectrum`, the same `z80` backend
  under a different machine convention: plain `z80`'s default link base,
  `$8000`, is in the RAM AMSDOS loads a binary into, so code, globals and
  scratch cells all land in RAM and no separate target is needed. The
  image must end below `$A67C`, where AMSDOS's and the firmware's own RAM
  begins (about 9.8KB); nothing checks this at link time (see
  `docs/known-bugs.md`). `--format=amsdos` (see `docs/using.md`'s
  `--format` row and `src/fileformat/amsdos/AmsdosFormat.h`) writes the
  128-byte header every CPC disk/tape binary carries.
  `src/rt/cpc/` drives the hardware directly, never calling the firmware.
  The CPC decodes I/O on the upper address byte only, so every access is
  `OUT (C),r`/`IN r,(C)` with B = `$7F` (Gate Array) or `$F4`/`$F6`/`$F7`
  (8255 PPI). Covered: pens/border and the screen mode (which also pages
  both ROMs out, since the bitmap and the stack sit under the upper ROM);
  pixels in modes 0, 1 and 2 using the bit layouts in the Firmware Manual
  (SOFT968 section 6.4); the 10-line keyboard matrix (joystick 0 is line
  9), read through PSG register 14 with the firmware's own scan sequence;
  and PSG register writes plus tone-period/tone/volume/noise/mixer
  helpers. Any function that touches a port first disables interrupts and
  leaves them off, because the firmware's interrupt handler rewrites the
  Gate Array's mode/ROM register from BC', its frame-flyback event
  rewrites the inks, and its keyboard scan shares the PPI/PSG bus. Not
  covered: disk access, the CRTC, and timed sound playback. The pixel
  functions and `cpc_cls()` stop at `$FDFF` (scanline 151): this backend's
  hardware stack starts at a fixed `$FF00` shared by every z80 platform
  (see `docs/known-bugs.md`), inside the CPC's screen RAM.
  Tests run on `tests/cpc_sim.py`, a z80-python model of the CPC's port
  decoding, Gate Array, ROM overlays, PPI, PSG, keyboard matrix and the
  firmware's interrupt handler; no CPC emulator runs in CI.
- **z80-zx81** — the Sinclair ZX81 with a 16K RAM pack, a separate `--target` with plain `z80`'s
  code generator and its own linker (`src/linker/factory/Zx81LinkerFactory.h`). Sources: the ZX81
  BASIC Programming manual's chapters 27-28 (memory layout, display file, system variables), Ian
  Logan and Frank O'Hara's ROM disassembly, and Martin Korth's nocash ZX80/ZX81 specifications.
  - **Loading and entry.** A program is loaded into RAM that BASIC leaves alone - by default
    `$6000` (`POKE 16388,0: POKE 16389,96: NEW` lowers RAMTOP to there), any other address with
    `--base` - and started from BASIC with `USR`. The ZX81 executes an opcode fetched from
    `$8000`-`$FFFF` as a NOP (that address range is how the ROM drives the display), so a link
    whose image reaches past `$8000` is an error. The entry object keeps BASIC's stack, IY
    (`$4000`) and I (`$1E`), calls the ROM's FAST routine (`$0F23`) before `main`, calls SLOW
    (`$0F2B`) after it when CDFLAG bit 6 showed SLOW mode on entry, and returns `main`'s result in
    BC, which is what `USR` gives back to BASIC. C code always runs in FAST mode: in SLOW mode the
    ROM's NMI handler ends each blank period with `JP (IX)` into its display routine, and compiled
    code uses IX as its frame pointer.
  - **No native file format.** `--format=raw` (plus the uniform `coff`/`elf`/`aout`) only. The
    ZX81's `.p` tape format is BASIC's SAVE of `$4009` up to E_LINE, which leaves out memory
    above RAMTOP where the program lives; code inside the saved area would have to sit in a REM
    line, which may not contain the byte `$76`.
  - **Runtime (`src/rt/zx81/`).** Text output writes ZX81 character codes (codes 0-63, bit 7 for
    inverse; not ASCII - `zx81_char_code()` converts) into the display file the D_FILE system
    variable points at: a NEWLINE (`$76`), then 24 lines each ended by NEWLINE. With RAMTOP under
    3 1/4K above `$4000` the ROM keeps a collapsed display file (bare NEWLINEs); `zx81_cell()`,
    `zx81_put_code()`, `zx81_print_at()` and `zx81_cls()` only write cells that already exist, so
    they never move the display file. `zx81_show()` runs SLOW mode for a number of frames
    (counted by the FRAMES system variable) so the screen is drawn while the program runs; it
    saves the C frame pointer and leaves IX to the ROM until it is back in FAST mode. Rows 22-23 are
    BASIC's lower screen, overwritten by its report line once the program returns.
    `zx81_key_row()` reads a keyboard half-row from port `$FE` with the row select on the upper
    address byte, the same read the ROM's KEYBOARD routine (`$02BB`) makes; in FAST mode that read
    also starts a vertical sync pulse, which only matters while a picture is being drawn.
    `zx81_copy()` prints the top 22 rows on the ZX Printer through the ROM's COPY routine
    (`$0869`), which returns at once without a printer; BREAK during a copy ends the program with
    report D. `zx81_ramtop()` reads RAMTOP. Not covered: driving the printer port `$FB` directly
    (only its pixel bit is documented), LPRINT-style output, cassette SAVE/LOAD, and sound or
    bitmap graphics, which the ZX81 doesn't have.
  - **Tests.** `tests/run_zx81_rt_tests.sh` and `examples/z80-zx81/test.py` run on
    `tests/zx81_sim.py`: z80-python with the 16K memory map, BASIC's USR entry state, and
    stand-ins for the ROM's FAST/SLOW/COPY entry points. While its display runs, every simulated
    frame checks that IX still holds the ROM's resume address and that A'F' is untouched, the two
    things that crash a real ZX81 in SLOW mode. No ZX81 ROM runs in CI, so the ROM routines
    themselves are modelled from the disassembly rather than executed.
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
  uses. Unlike the ZX81's display file, which floats with BASIC's program and is drawn by the ROM
  (see `z80-zx81`'s entry above), the Ace has a fixed memory-mapped character-cell screen: a 768-byte
  display file (`$2400`-`$26FF`, 32 columns by 24 rows, one byte per cell - bit 7 selects inverse
  video, bits 6-0 select a character) and a writable, 1K character generator (`$2C00`-`$2FFF`,
  128 characters, 8 bytes each) the ROM itself builds the initial font into but a program can
  freely redefine - genuinely unlike the Spectrum's/ZX81's own ROM-resident, read-only fonts.
  Assumes the 48K RAM expansion (RAM `$4000`-`$FFFF`), the same "assume the platform's maximum
  configuration" convention `zx spectrum`'s own entry above takes, since the unexpanded Ace's
  built-in 3K (`$2000`-`$3FFF`) sits below both `z80`'s own `$8000` link base and its `$FF00`
  hardware stack. A single I/O port, `$FE` (k1.spdns.de's own ROM `io.txt` transcription),
  carries three things at once: the keyboard matrix (the half-row select byte on the upper
  address bus, the same `IN A,(n)` quirk `z80-zx81`'s/`zx spectrum`'s own entries above use, just with
  the Ace's own 8-half-row layout), the speaker (every `IN`/`OUT` on this port clicks it), and the
  cassette interface (bit 3 of an `OUT` drives MIC-OUT, bit 5 of an `IN` reports EAR-IN).
  `src/rt/ace/`'s own keyboard primitive is offered only as the undecoded raw half-row read, the
  same `zx81_key_row()`-style "no ASCII table" choice, because nothing consulted describes the
  ROM's own debounce/multi-key-rejection behavior precisely enough to reproduce here.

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
- **sm83-gameboy** — real Sharp SM83 assembly/machine code (`SM83Assembler.h`), the Nintendo Game
  Boy's own CPU: a cut-down Z80 variant, not object-code compatible with it (Pan Docs, "CPU
  Instruction Set" and "CPU Comparison with Z80"). Dropped relative to the Z80: IX/IY and every
  indexed addressing mode; the shadow register set (EXX, EX AF,AF', and EX DE,HL/EX (SP),HL,
  which don't exist either); the I/R registers; IN/OUT (there are no I/O ports, only
  memory-mapped registers); every ED-prefixed instruction (NEG, RLD, RRD, IM 0/1/2, RETN, and the
  LDI/LDIR/LDD/LDDR/CPI/CPIR/CPD/CPDR/INI/INIR/IND/INDR/OUTI/OTIR/OUTD/OTDR block group - SM83 has
  no 0xED prefix at all, so RETI is a plain one-byte opcode, 0xD9, the slot EXX occupies on Z80);
  DJNZ (that opcode slot is STOP); the undocumented SLL shift; and four of the eight flow
  conditions (PO/PE/P/M - SM83's F register has only Z, N, H and C). Added relative to the Z80:
  `ld a, [hli]`/`ld a, [hld]`/`ld [hli], a`/`ld [hld], a` (the auto-increment/decrement forms at
  the opcode slots Z80's `LD HL,(nn)`/`LD A,(nn)`/`LD (nn),HL`/`LD (nn),A` occupy - SM83 has no
  direct `LD rr,(nn)`/`LD (nn),rr` for any pair at all, including HL, other than `LD (nn),SP`,
  which is store-only); `ldh a, [n]`/`ldh [n], a`/`ldh a, [c]`/`ldh [c], a` (high-RAM/IO access,
  `$FF00+n`/`$FF00+c`); `ld [nn], sp`; `add sp, e` and `ld hl, sp+e`/`ld hl, sp-e` (`e` a signed
  byte); and `stop` (opcode `$10`, followed by a reserved zero byte). `swap r`/`swap [hl]` takes
  the Z80's undocumented SLL's CB `$30`-`$37` slot with different semantics (swap a byte's two
  nibbles). There is no ADC HL,ss/SBC HL,ss (ED-prefixed on the Z80) - only a plain ADD HL,ss -
  so `SM83Codegen.cpp` builds a carry-in 16-bit add, and every 16-bit subtract (there's no SBC
  HL,ss even without a carry-in), from the accumulator a byte at a time
  (`emitAddHLDE()`/`emitSubHLDE()`); a multi-word `<`/`<=`/`>`/`>=` additionally captures that
  subtract's borrow into a byte before the next word's equality test (`or`) would otherwise
  clobber it (`emitWideCompareStep()`). `long`/`long long` multiply, divide and modulo are the
  same bit-serial loops over the `wa*`/`wb*`/`wr*` scratch cells as the Z80/8080 backends use,
  so a small divisor against a large dividend can take many thousands of iterations (see
  `tests/sm83/div_large_small.c`). There is also no hardware frame-pointer register (no IX) at
  all: unlike Z80's `ix`, the frame pointer is a plain memory cell, `fp`, following the 8080
  backend's own pattern, except that SM83 has no single instruction to load/store a register
  pair from/to a fixed address either (not even HL - see below), so every `fp` read/write goes
  through a 4-instruction accumulator round trip (`loadPairFromCell()`/`storePairToCell()`).

  Every named 16-bit cell this backend keeps (`ac`, `ptr`, `fp`, the wide scratch cells, even a
  Global's own label) is read/written a byte at a time through `a`, never a bare `ld hl,
  [cell]`: SM83 repurposes the Z80 opcodes for `LD HL,(nn)`/`LD (nn),HL` as the auto-increment
  forms above, and has no ED-prefixed equivalent for BC/DE/SP. The assembler covers SM83's
  complete documented instruction set: every 8-bit and 16-bit load including the auto-increment/
  `ldh`/`sp`-relative forms above; PUSH/POP of BC/DE/HL/AF; the eight 8-bit ALU operations and
  INC/DEC on a register, an immediate and (HL); 16-bit INC/DEC, ADD HL,ss and ADD SP,e; DAA, CPL,
  CCF, SCF, NOP, HALT, STOP, DI, EI; the accumulator rotates, RLC/RRC/RL/RR/SLA/SRA/SWAP/SRL;
  BIT/SET/RES; JP/JR/CALL/RET with their four real conditions, JP (HL), RETI, RST. Memory
  operands are written in brackets (`ld a, [hli]`, `jp [hl]`), and `m` is a bracket-free synonym
  for `[hl]` in an 8-bit register position. IX/IY forms, EXX, shadow-register ops, I/O, the
  ED-prefixed block group and the four missing flow conditions are all compile errors naming the
  offending mnemonic and explaining which Z80 feature it belongs to instead, not silently
  accepted; `tests/sm83_assembler_test.cpp` checks every mnemonic group's exact encoding against
  the opcode table above, including these rejections.

  The program always runs from a 32KB "ROM ONLY" (no memory bank controller) cartridge, entered
  at `$0100` (`src/codegen/sm83/SM83GameboyEntry.h`): `nop`/`jp start` there, the 48-byte Nintendo
  logo bitmap the console's boot ROM checks byte-for-byte at `$0104`, the rest of the header left
  zeroed (filled in by the format writer below), then `start`, which `di`s, points SP at `$E000`
  (the top of Work RAM), zero-fills all of Work RAM below it in its own small loop (there's no
  LDIR on this chip - see above), runs every linked object's own renamed ram-init routine, calls
  `main`, and parks in a `jp` to itself. Work RAM (`$C000`-`$DFFF`) holds every writable global
  and shared scratch cell, reserved with the assembler's `ram` directive (same convention as
  `z80-coleco`'s own entry above) and placed by the linker from `$C000` upward; code, string
  literals and `const` globals stay in ROM, so (as on a real cartridge) writing to a string
  literal has no effect - `tests/run_tests.sh`'s `is_known_unsupported()` skips the handful of
  shared tests that rely on being able to. A link needing more RAM than fits below `$DE00` fails
  with an error. This is a genuine scope cut, not an oversight: a banked (`MBC1`/`MBC5`/...)
  cartridge over 32KB isn't supported.

  Also supports `--format=gbrom` (see `docs/using.md`'s own `--format` row and
  `src/fileformat/gameboyrom/GameboyRomFormat.h`): the real Game Boy cartridge header (Pan Docs,
  "The Cartridge Header") at `$0100`-`$014F` - the entry point and logo left exactly as the
  linked program's own, a fixed title (`RCC PROGRAM`, this project having no per-program title
  any more than `z80-coleco`'s own fixed `GAME_NAME` does), cartridge type `$00` (ROM ONLY), ROM
  size `$00` (32 KiB), RAM size `$00` (none), destination code `$01`, and both checksums computed
  over the finished image per the documented algorithms. Reading validates the logo and both
  checksums.

  `src/rt/gameboy/` (`gameboy.h`, split into `gameboy.c`/`gameboy_lcd.c`/`gameboy_timer.c`/
  `gameboy_sound.c`) covers every piece of hardware this console memory-maps (Pan Docs, "Hardware
  Registers"): LCD on/off and every LCDC/STAT/palette/scroll/window register, VBlank waiting,
  background tile-map/tile-data access (`gameboy_set_tile()`/`gameboy_load_tile_pattern()`);
  the joypad, as a single inverted bitmask; the timer (DIV/TIMA/TMA/TAC); and the sound
  registers, as raw pokes (`gameboy_sound_poke()`/`gameboy_sound_peek()`) - sequencing a
  real player on top of those is a program's own job, like every other target's runtime here.
  There is no BIOS and no built-in font (the console itself draws nothing but the logo before
  handing off to the cartridge), so there is no ready-made character set to draw into the
  background tile map without this runtime inventing one - `gameboy_set_tile()`/
  `gameboy_load_tile_pattern()` are the primitives a program builds its own text (or any other
  graphics) from, and the one character output this runtime provides outright is
  `gameboy_putc()`/`gameboy_puts()` over the serial (link cable) port with the chip's own
  internal clock, the simplest hardware here that can carry a byte off the system with no font
  of its own required. `make test` runs `tests/run_gameboy_rt_tests.sh`, which links every
  function against the real cartridge header/entry sequence above and runs it on
  [PyBoy](https://github.com/Baekalfen/PyBoy) (`pip install pyboy`), a real, independent Game Boy
  emulator - not a stand-in - checking hardware registers and VRAM contents directly;
  `tests/run_tests.sh --target=sm83` runs the full shared `tests/*.c` suite the same way, polling
  for the entry sequence's own halt loop rather than a fixed tick count (a large-dividend small-
  divisor division can legitimately take a while - see above); `examples/sm83-gameboy/` is an
  end-to-end example exercising the runtime and checked the same way.
- **6809** — real Motorola 6809 assembly/machine code (`M6809Assembler.h`),
  a bare flat binary loaded/entered at `$3000` (12288). Big-endian, unlike
  every other target documented so far on this page. Values live in the
  same fixed memory cells (`ac`/`_bc`/`cx`/`dx`/`ptr`, plus `wa0`-`wa3`/
  `wb0`-`wb3`/`wret0`-`wret3`/`wacc` for `long` values, all defined by the
  linker's entry object in a `--link`ed program) as `z80`/`8080`,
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
  reasoning as `z80`/`8080`. A binary operator's left operand waits on
  the stack (`PSHS`/`PULS`) while its right operand is evaluated, so
  nested expressions and calls can reuse the fixed cells freely. A `char`
  parameter is pushed as a whole 16-bit word and read from its second
  (low) byte. `tests/run_tests.sh --target=6809` runs the shared test
  battery on `tests/m6809_cpu.py`, an MC6809 core written for this
  project from the data sheet's opcode map. Also supports
  `--format=decb` (see `docs/using.md`'s own `--format` row), the real
  CoCo `LOADM`/`CLOADM` binary-file convention.

  `src/rt/coco/` is a TRS-80 Color Computer (CoCo 1/2) runtime in four
  objects, all reaching the hardware through fixed memory-mapped
  addresses (video RAM, PIA0 `$FF00`, PIA1 `$FF20`, the SAM's set/clear
  pairs at `$FFC0`-`$FFDF`) rather than ROM calls:
  - `coco.lib`: the 32x16 text screen at `$0400` (direct writes with
    and without a tracked cursor, scrolling, raw VDG codes) and Color
    BASIC-style 64x32 semigraphics-4 `SET`/`RESET`/`POINT`. Characters
    are written as the VDG's normal-video codes (`(c & 63) | 64`, since
    data bit 6 drives the VDG's INV input); lowercase is shown as
    inverse-video uppercase, as Color BASIC shows it.
  - `coco_input.lib`: polled keyboard-matrix scanning (raw columns, one
    key, ASCII decode with SHIFT, wait-for-key), the four joystick axes
    read by successive approximation against the DAC through the
    comparator, and the two fire buttons.
  - `coco_sound.lib`: the analog multiplexer and sound enable, direct
    6-bit DAC writes and a square-wave tone loop (pitch in delay-loop
    iterations, not hertz).
  - `coco_video.lib`: the eight VDG/SAM graphics modes (Color BASIC's
    `PMODE` 0-4 among them) and text mode, the SAM display offset, and
    pixel set/read and fill for whichever mode is current.

  A program runs alongside Color BASIC after `LOADM`/`EXEC`, with
  BASIC's IRQ still active. The backend uses no direct page: code,
  globals and the fixed cells all live in the image from `$3000` up and
  the stack starts at `$7F00`, so nothing touches BASIC's `$0000`-`$03FF`
  workspace, the text screen, Disk BASIC's buffers or the graphics page
  `COCO_GFX_PAGE` (`$0E00`); the machine needs 32K of RAM. The cassette
  port, RS-232 bit-banger and floppy controller (all timing- or
  NMI-dependent), the field-sync interrupt (owned by BASIC's IRQ
  handler), single-bit sound and CoCo 3 GIME features are not covered.
  `tests/run_coco_rt_tests.sh` runs the library on `tests/coco_sim.py`
  (the CPU core plus a model of the PIAs, SAM and BASIC's post-`EXEC`
  state, with a periodic IRQ), and `examples/6809-coco`'s `make test`
  runs its program the same way.

  `src/rt/dragon32/` is a Dragon 32 runtime in five objects. The Dragon
  shares the CoCo's 6847 VDG, SAM and PIA addresses, so the text,
  semigraphics, sound and video objects match `coco`'s, with these
  differences:
  - `dragon32.lib`: the text screen, normal-video character codes,
    lowercase as inverse uppercase and 64x32 semigraphics-4, as `coco.lib`.
  - `dragon32_input.lib`: the Dragon's keyboard matrix, whose rows differ
    from the CoCo's (digits and punctuation on rows 0-1, letters and
    arrows on rows 2-5, ENTER/CLEAR/BREAK/SHIFT on row 6), plus the
    joystick axes and fire buttons.
  - `dragon32_sound.lib` and `dragon32_video.lib`: the DAC and the
    VDG/SAM modes, as `coco`'s. PIA1 port A bit 1 is the printer strobe
    on the Dragon, so every DAC write keeps that bit as it was. The
    graphics page `DRAGON32_GFX_PAGE` is `$0C00`, DragonDOS's first
    graphics page.
  - `dragon32_io.lib`: the parallel printer port (busy line, data on
    PIA0 port B, inverted strobe), the cassette motor relay, cassette
    block reads and writes through the BASIC ROM's vectors at
    `$A004`-`$A00D` (CASSON, RDBLK, WRBLK, WRLDR), and BASIC's 50Hz
    TIMER count at `$0112`.

  Single-bit sound, bit-level cassette I/O, the printer acknowledge line
  and the cartridge FIRQ are not covered. `tests/run_dragon32_rt_tests.sh`
  runs the library on `tests/dragon32_sim.py` (`coco_sim.py`'s model plus
  the printer port, motor relay, TIMER-counting IRQ and stand-ins for the
  four ROM cassette routines), and `examples/6809-dragon32`'s `make test`
  runs its program the same way. The cassette tests check the calling
  sequence and register preservation against those stand-ins, not real
  tape timing.

  `src/rt/dragon64/` is a Dragon 64 runtime in six objects. The Dragon 64
  is a Dragon 32 with 64K of RAM, a second BASIC ROM and a 6551 ACIA, so
  `dragon64.lib`, `dragon64_input.lib`, `dragon64_sound.lib`,
  `dragon64_video.lib` and `dragon64_io.lib` match `dragon32`'s objects
  of the same role, with these differences:
  - PIA1 port B bit 2 (`$FF22`) is an output selecting the 32K-mode or
    64K-mode BASIC ROM. `dragon64_video_mode()` keeps bits 2-0 of `$FF22`
    as they were, so it never switches the ROM.
  - BASIC runs in 32K mode (SAM map type 0, the ROM at `$8000`-`$BFFF`,
    indirect jump table at `$A000`) or, after a bare `EXEC`, in 64K mode
    (map type 1, BASIC copied into RAM at `$C000`-`$FEFF`, jump table at
    `$E000`). `dragon64_basic_64k()` tells them apart by whether a write
    to `$A000` sticks (interrupts masked, byte restored), and the
    cassette block routines call CSRDON, BLKIN, BLKOUT and WRTLDR through
    the table of the mode found. The cassette parameters at `$007C` and
    TIMER at `$0112` are the same in both modes.
  - `dragon64_serial.lib`: the ACIA at `$FF04`-`$FF07` (data, status and
    programmed reset, command, control), polled: set-up for 8 data bits,
    2 stop bits, no parity at any of the fifteen crystal-derived rates
    (50-19200 baud) with both ACIA interrupts disabled, baud-rate change,
    status, transmit and receive readiness, blocking send and receive,
    and a non-blocking receive.

  Single-bit sound, bit-level cassette I/O, the printer acknowledge line,
  the cartridge FIRQ, interrupt-driven serial I/O (the ACIA's IRQ shares
  the CPU's IRQ line and BASIC's handler doesn't service it) and
  switching between 32K and 64K mode are not covered.
  `tests/run_dragon64_rt_tests.sh` runs the library on
  `tests/dragon64_sim.py` (`dragon32_sim.py`'s model plus the ROM select
  line, the ACIA, and BASIC's 64K mode with RAM above `$8000` and the
  jump table at `$E000`), in both modes, and `examples/6809-dragon64`'s
  `make test` runs its program the same way. As with the Dragon 32, the
  cassette tests check the calling sequence against stand-ins, and the
  serial tests check register use against the R6551's documented
  behaviour, not a real line.
- **6809-vectrex** — a separate `--target`, sharing `6809`'s codegen and calling convention but
  building a GCE Vectrex cartridge at `$0000` instead of a `$3000` RAM image, both for a single-file
  build and for `--link` (`VectrexLinkerFactory.cpp`). The image starts with the cartridge header
  the BIOS reads before running anything (`M6809VectrexEntry.h`): a copyright string starting
  "g GCE" and ending `$80`, a music pointer, title size/position bytes and a title string, all
  fixed (a C program can't customize them, the same limitation `z80-coleco`'s header has). The
  BIOS jumps to the byte after the title, where `_start` sets the stack to `$CBEA` (the BIOS's
  `Vec_Default_Stk`) and calls `main`. `--link` also supports `--format=vectrex` (see
  `docs/using.md`'s `--format` row), the cartridge ROM image
  (`src/fileformat/vectrex/VectrexFormat.h`), padded with `$FF` up to the nearest of the
  conventional 4/8/16/32 KiB non-bankswitched cartridge sizes. Globals and the compiler's scratch
  cells are placed in the cartridge image, which real hardware can't write - see
  `docs/known-bugs.md`.

  `src/rt/vectrex/` wraps the console's BIOS ROM routines and RAM variables; the Vectrex has no
  video RAM, the display being an analog vector CRT the BIOS drives through the VIA and DAC. Entry
  addresses, register conventions and data formats come from the commented BIOS disassembly by
  Bruce Tomlin and Fred Taft as revised by Christopher Salomon (`bios.asm` and `VECTREX.INC`,
  playvectrex.com/designit/chrissalo/), which reassembles the production BIOS. Every wrapper sets
  DP to `$D0` as the BIOS requires and saves U (the frame pointer) and Y where a routine changes
  them. It covers:

  | Area | Functions | BIOS routines / RAM |
  |---|---|---|
  | Frame and beam | `vectrex_wait_recal`, `vectrex_frame_count`, `vectrex_reset0ref`, `vectrex_intensity`, `vectrex_set_scale`, `vectrex_set_dot_dwell` | `Wait_Recal`, `Vec_Loop_Count`, `Reset0Ref`, `Intensity_a`, VIA T1 latch `$D004`, `Vec_Dot_Dwell` |
  | Dots, moves and lines | `vectrex_moveto`, `vectrex_dot`, `vectrex_draw_line`, `vectrex_draw_vlc`, `vectrex_moveto_draw_vlc` | `Moveto_d`, `Dot_d`, `Draw_Line_d`, `Draw_VLc`, `Mov_Draw_VLc_a` |
  | Text | `vectrex_text_size`, `vectrex_print_str` | `Vec_Text_HW`, `Print_Str_d` (character codes `$20`-`$6F`: ASCII space to `_`, then icons) |
  | Buttons and joysticks | `vectrex_read_buttons`, `vectrex_buttons_held`, `vectrex_read_joysticks`, `vectrex_read_joysticks_analog`, `vectrex_joy1_x`/`_y`, `vectrex_joy2_x`/`_y` | `Read_Btns`, `Vec_Btn_State`, `Joy_Digital`, `Joy_Analog`, `Vec_Joy_1_X`-`Vec_Joy_2_Y` |
  | Sound | `vectrex_sound_byte`, `vectrex_sound_off`, `vectrex_music_start`, `vectrex_music_update`, `vectrex_do_sound`, `vectrex_music_playing`, `VECTREX_MUSIC_*` tune addresses in the BIOS ROM | `Sound_Byte`, `Clear_Sound`, `Vec_Music_Flag`, `Init_Music_chk`, `Do_Sound` |
  | Random numbers | `vectrex_random` | `Random` |

  Coordinates are signed 8-bit offsets from the current beam position, scaled by the scale
  factor. The score, rotation, rise/run, game-select, explosion-sound and patterned-vector-list
  routines are not wrapped.

  There is no Vectrex BIOS ROM image in this project. `tests/vectrex_sim.py` runs cartridge images
  on `tests/m6809_cpu.py` with stand-ins at the BIOS entry points that check each routine's entry
  conditions from the disassembly, apply its documented effect on registers and BIOS RAM, and
  overwrite the registers it trashes. `tests/run_tests.sh --target=6809-vectrex` runs the shared C
  test programs (and `tests/6809/`) this way, `tests/run_vectrex_rt_tests.sh` tests the runtime,
  and `examples/6809-vectrex`'s `make test` runs its program for several frames. These check the
  calling sequences, not the analog display, the sound chip or BIOS timing.
- **tms9900** — real TMS9900 assembly/machine code (`TMS9900Assembler.h`),
  a genuinely different architecture from every other target on this
  page: its 16 "registers" (`r0`-`r15`) aren't real CPU registers at
  all, just 16 RAM words addressed through a separate Workspace Pointer
  (`WP`, set once via `LWPI`) - see `TMS9900Codegen.h`'s own header
  comment for the full register convention this backend adopts. Full
  orthogonal addressing (register/indirect/indirect-autoincrement/
  symbolic/indexed) reaches a Local/Param's own frame slot in one
  instruction (`[r10+N]`/`[r10-N]`, the real Indexed mode). `*`/`/`
  use the real hardware `MPY`/`DIV` (16x16→32 multiply, 32÷16→16r16
  divide); `DIV` is unsigned-only in hardware, so signed division
  divides the operands' magnitudes (`ABS`) and fixes the quotient/
  remainder's sign afterward. `<<`/`>>` use the real hardware
  `SLA`/`SRL`/`SRA`, whose count comes from an immediate or, when that
  field is 0, from `r0`'s low nibble at runtime (a zero count skips the
  shift, since the hardware treats it as 16). Comparisons use `C lhs,rhs`
  (flags describe the first operand against the second) with the signed
  `JLT`/`JGT` and unsigned `JL`/`JLE`/`JH`/`JHE` jumps; signed `<=`/`>=`
  have no jump of their own and are the negation of `JGT`/`JLT`. Format 2
  jumps reach only -128..127 words, so control flow around statements and
  subexpressions jumps over a `B` to the target. There's no plain bitwise
  AND instruction - only `SZC` (`dst &= ~src`) and `SOC` (`dst |= src`) -
  so `&` is `INV` plus `SZC`. `BL` sets `r11` to the return address (no
  hardware call stack exists), and a nested call saves/restores `r11`
  around it. `long`/`long long` aren't implemented - every such code path
  throws an error rather than emitting wrong code. Code and data start at
  `$2000` and the stack at `$F000`, inside the TI-99/4A's 32K memory
  expansion; the linker doesn't check that an image ends by `$3FFF`, where
  the low expansion ends (see `docs/known-bugs.md`). `tests/tms9900_sim.py`
  executes programs (instruction semantics from MAME's `tms9900.cpp`,
  plus a TI-99/4A machine model); `tests/run_ti994a_rt_tests.sh` runs the
  code-generation and runtime tests on it, while `tests/run_tests.sh
  --target=tms9900` is compile-only.

  `src/rt/ti994a/` is the TI-99/4A runtime, in six objects:
  `ti994a.lib` (VDP port primitives, register/VRAM access including block
  copy/fill, display on/off, backdrop color, frame wait, `LIMI 0`,
  Graphics Mode I and 40-column Text mode setup, name-table text) with
  `ti994a_font.lib` (an 8x8 font for ASCII 32-126 that both text modes
  load into the pattern table - the public-domain `font8x8_basic`, since
  the console's own font sits in GROM at revision-dependent addresses),
  `ti994a_video.lib` (Graphics Mode I tile colors and patterns, the 32
  hardware sprites with position, pattern, color, early clock, list end,
  size and magnification), `ti994a_bitmap.lib` (Graphics Mode II as a
  256x192 bitmap with per-row colors, and Multicolor mode as 64x48
  blocks), `ti994a_sound.lib` (tone period, Hz-to-period conversion,
  attenuation and noise control for the sound chip at `$8400`) and
  `ti994a_cru.lib` (single CRU bit read/write through `SBO`/`SBZ`/`TB` in
  `asm{}`, the keyboard matrix as raw rows, single keys, any-key,
  modifiers, Alpha Lock and ASCII decoding, both joysticks, the cassette
  motor/audio-gate/tape-out/tape-in lines and the TMS9901's 14-bit
  timer). The VDP and sound chip are memory-mapped, reached with plain
  pointer stores and loads; the keyboard, joysticks, cassette and timer
  are TMS9901 CRU bits, with assignments taken from MAME's TI-99/4A
  driver and the Ninerpedia CRU table (`ti994a.h` lists them). The
  program starts at rcc's own `_start`, not through the console's
  cartridge boot, so a program calls one of the `ti_vdp_init_*_mode()`
  functions before drawing. Not covered: cassette data encoding (its
  bit timing isn't documented in a source this project has), the speech
  synthesizer, GROM access and disk/peripheral DSRs. `examples/
  tms9900-ti994a` prints a greeting and its `test` target runs it on the
  simulator.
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
- **i386-pcbios** — `i386`'s own backend, unmodified (`makeBackend()` hands it the plain
  `I386Codegen`; only the *linker's* entry stub and output formats differ), targeting a real,
  from-power-on, BIOS-booted PC: no GRUB, no Multiboot header, no DOS, no OS of any kind.
  `--format=img` (`src/fileformat/pcbiosboot/PcBiosBootDisk.h`) writes a standard 1.44MB 3.5"
  floppy image whose first sector is a hand-generated 16-bit boot sector
  (`src/bootloader/i386pcbios/PcBiosBootSector.h`): it loads the rest of the program directly
  off the disk via `INT 13h`, builds a flat GDT, switches to 32-bit protected mode, and jumps
  straight into it — no second loader stage, no relocation copy (the program is loaded directly
  at the address it will run from). The boot sector reloads `ds`/`es`/`ss` to the flat data
  selector *before* the final far jump, not after: the payload is assembled by `I386Codegen`'s
  usual 32-bit dialect, which assumes every segment register is already flat on entry, while the
  boot sector itself is still assembling under the 16-bit `I8086Assembler` dialect (via
  `assembleI286`, since `lgdt`/`lmsw` are 80286+ instructions) right up to that jump — reloading
  segments afterward, under a 32-bit-default code segment, would assemble with the wrong operand
  width.

  Scope is deliberately track-0/head-0 only (the same restriction `6502-a2boot` uses, for the
  same reason — no seek/track-stepping code): one `INT 13h` call reads physical sectors 2-18 of
  cylinder 0, head 0, so the linked program is capped at 17*512 = 8,704 bytes;
  `PcBiosBootDiskWriter::write()` rejects anything bigger outright. The load address
  (`kI386PcBiosBaseAddress` = `0x7E00`, right after the boot sector itself, overridable with
  `--base=`) must fit in 16 bits — it's used as both the `INT 13h` destination-buffer offset and
  the final far jump's offset, neither of which this dialect ever emits as a 32-bit immediate.

  Unlike `6502-a2boot` (which ships with an explicitly-flagged, unverified GCR-decode risk — see
  that entry above — because this project has no Apple II disk-controller emulation), this
  mechanism has **no unverified piece**: it was hand-verified end-to-end under
  `qemu-system-i386`'s own GDB stub, booting a real compiled program from a cold reset through
  real BIOS POST, the boot sector's own `INT 13h` load and protected-mode switch, and into the
  payload — confirmed by reading back `CS=0x0008` (proving the mode switch actually happened)
  and `EAX` holding `main()`'s real return value. `tests/run_pcbios_boot_tests.sh` (via
  `tests/qemu_pcbios_boot_run.py`) repeats exactly this against the real `rcc` CLI output on
  every test run.

  Real-mode BIOS calls (`INT 10h`/`13h`/`16h`, what `src/rt/pcbios/` wraps for `8086-dos`) aren't
  reachable once protected mode is entered, so this target has its own runtime library,
  `src/rt/pcboot/` (`pcboot.c`/`.h`/`.lib`), which talks to the VGA card directly instead: text
  output goes straight to the 80x25 text-mode buffer's fixed physical address `0xB8000` (the BIOS
  already leaves the card in that mode from POST), with no real hardware cursor (`pcboot_set_
  cursor()` only moves where the next character prints) and no scrolling. `examples/i386-pcbios/`
  links it; `tests/run_pcboot_rt_tests.sh` boots two small programs under `qemu-system-i386` and
  reads the VGA buffer back to confirm `pcboot_puts()`/`pcboot_clear_screen()`/`pcboot_set_attr()`/
  `pcboot_set_cursor()` actually wrote what they should.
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
- **cortex-m33** — the same `ArmMCodegen`/`ArmMAssembler` backend as `cortex-m3`/`m4`/`m7` above,
  reused unchanged for the Cortex-M33 (ARMv8-M Mainline). Non-secure ARMv8-M Mainline's
  Thumb/Thumb-2 instruction set is a strict superset of ARMv7-M's, so every instruction this
  backend emits or accepts already runs on a Cortex-M33; `asm { }` additionally defines
  `__CORTEX_M33__` (and `__CORTEX_M3__`, same as `m4`/`m7`). The Security Extension
  (TrustZone) - `sg`, `bxns`, `blxns`, the `tt`/`tta`/`ttat`/`ttt` family, and secure-state
  stack handling - is not modeled: this project has no security-state model, so those
  mnemonics are rejected like any other unknown instruction. Shares `cortex-m3`'s own known
  bugs (`docs/known-bugs.md`) byte-for-byte, since it's the identical backend. No verified
  RP2350 (or other Cortex-M33) emulator exists for this project to run it under - see
  `docs/known-bugs.md`'s own entry - so this target is compile-only, same as `tms9900`.
- **cortex-m33-rp2350** — the RP2350 (as on a Raspberry Pi Pico 2): `--target=cortex-m33`
  plus `--format=uf2` (the real BOOTSEL-drive flashing format, `src/fileformat/uf2/
  Uf2Format.h` - a sequence of 512-byte blocks, each with its own start/end magic, target
  address and the RP2350-Arm-Secure family ID `0xe48bff59`) and `src/rt/rp2350/`'s SIO/UART0
  runtime library (`rp2350.h`/`rp2350.c`): GPIO through SIO's single-cycle `GPIO_OUT_SET`/
  `GPIO_OUT_CLR`/`GPIO_OE_SET`/`GPIO_OE_CLR` registers (after routing the pin to SIO via its
  IO_BANK0 `CTRL` FUNCSEL field and configuring its PADS_BANK0 pad), and UART0 (a PL011-
  compatible core) for `putc`-style output, both only reachable once their RESETS bit is
  cleared. `--base=0x10000000` places a linked program at RP2350's real flash XIP base;
  `cortex-m33`'s own `--target=cortex-m33` entry/exit stub sets the initial stack pointer to
  `0x20081000`, near the top of RP2350's 520KB SRAM, instead of the bare `cortex-m3`/`m4`/`m7`
  stub's arbitrary 1MB constant (`src/linker/factory/ArmMLinkerFactory.cpp`). Deliberately out
  of scope: the Hazard3 RISC-V core RP2350 can alternatively boot into (this backend only
  targets the Cortex-M33 side); the clock generator (XOSC/PLL) and power manager, so every
  peripheral runs off whatever clock is already running (`docs/known-bugs.md` has the UART
  baud-rate consequence); and anything needing them (USB, PIO blocks, precise timing). See
  `examples/cortex-m33-rp2350/` for a working "hello world" (LED + UART) and its own README for
  exactly what it does and doesn't verify.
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
  There's no OS, PROM/OpenBoot, or modeled device to call for I/O (the real Sun SPARCstation
  IPX's sun4c MMU, SBus, Lance Ethernet, NCR SCSI and cgthree framebuffer have no model in
  qemu's bare `-M none` machine either), so `src/rt/ipx/` (`ipx.c`/`ipx.h`, named after that
  machine) is a small general-purpose library instead of a hardware-specific one:
  `memset`/`memcpy`/`memmove`/`memcmp`, `strlen`/`strcpy`/`strncpy`/`strcmp`/`strncmp`, `abs`,
  `itoa`/`utoa` (all prefixed `ipx_`), and `ipx_halt()` to stop the CPU from anywhere via a
  self-branch (`halt: ba halt`) `asm { }` loop, since SPARC has no single `halt` instruction.
  `tests/run_ipx_rt_tests.sh` checks it under `qemu-system-sparc`, in CI; `examples/sparc-ipx/`
  builds and runs a small program against it the same way.
- **vax-KA780** — 32-bit VAX machine code, assembled in process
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
  predefined macro (`__VAX8650__`, `__MICROVAX3900__`, etc. - `vax-KA780`
  itself gets `__VAX_KA780__`, its dash turned into an underscore to make
  a valid macro name - always alongside the family's `__VAX__`/`__vax__`)
  is the only thing that tells them apart in source. The assembler, and so `asm { }`, accepts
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
  alongside the shared corpus by `tests/run_tests.sh --target=vax-KA780`,
  and `tests/run_link_tests.sh --target=vax-KA780` covers more cross-object
  linking. `vax_assembler_test` runs under `make test`; the simulator
  checks run in CI. None of its 32 aliases listed above are separately
  runnable here - same backend, provably byte-identical output. There's
  no OS, BIOS, or modeled device to call for I/O, so `src/rt/vax780/`
  (`vax780.c`/`vax780.h`) is a small general-purpose library instead of a
  hardware-specific one: `memset`/`memcpy`/`memmove`/`memcmp`,
  `strlen`/`strcpy`/`strncpy`/`strcmp`/`strncmp`, `abs`, `itoa`/`utoa`
  (all prefixed `vax780_`), and `vax780_halt()` to stop the CPU from
  anywhere via a one-instruction `asm { }` block. `tests/run_vax780_rt_tests.sh`
  checks it on open-simh, in CI.
- **ns32k** — National Semiconductor Series 32000 machine code (NS32016, NS32032, NS32332 and
  NS32532 - one backend, since they share the instruction set and every instruction the compiler
  emits), assembled in process (`src/codegen/ns32k/NS32kAssembler.h`); predefined macros
  `__NS32K__`/`__ns32k__`. The assembler, and so `asm { }`, covers the whole instruction set in
  the databook's formats 0-15: integer arithmetic, logic, shifts and rotates, quick (`ADDQ`/
  `CMPQ`/`MOVQ`/`ACB`) and `Scond`, `MEI`/`DEI` and the `MOVX`/`MOVZ` extensions, packed decimal
  (`ADDP`/`SUBP`), bit and bit-field (`TBIT`/`SBIT`/`CBIT`/`IBIT` and their interlocked forms,
  `FFS`, `EXT`/`INS`, `EXTS`/`INSS`, `CVTP`), array (`INDEX`/`CHECK`), string (`MOVS`/`CMPS`/
  `SKPS` and their translated `T` forms, with `b`/`w`/`u` options) and block (`MOVM`/`CMPM`,
  length in bytes) instructions, `MOVSU`/`MOVUS`, every branch, `BSR`/`RET`, `JUMP`/`JSR`,
  `CASE`, the modular `CXP`/`CXPD`/`RXP`, `ENTER`/`EXIT`/`SAVE`/`RESTORE` with register lists,
  `ADJSP`, `LPR`/`SPR` on every dedicated register (`DCR`/`BPC`/`DSR`/`CAR`/`USP`/`CFG` are the
  NS32532's), `BICPSR`/`BISPSR`, `SETCFG`, `RETT`/`RETI`, `SVC`/`BPT`/`FLAG`/`DIA`/`WAIT`/`NOP`,
  the NS32081/NS32381 floating-point instructions (format 9 conversions, `LFSR`/`SFSR`, format 11
  arithmetic, and the NS32381's format 12 `REM`/`SQRT`/`POLY`/`DOT`/`SCALB`/`LOGB`/`ATAN2`/
  `SICOS`), the MMU's `LMR`/`SMR`/`RDVAL`/`WRVAL` (NS32082 and NS32532 register names), the
  NS32532's `CINV`, and the custom-slave formats 15.0/15.1/15.5/15.7. Operand syntax: `r0`-`r7`,
  `f0`-`f7`, `disp(rN)`, `disp2(disp1(fp|sp|sb))`, `disp(fp|sp|sb)`, `$imm` (a bare constant is
  an immediate too; `$1.5` is an IEEE single or double constant), `@abs`, `ext(n)+disp`, `tos`,
  a label or `*+disp`/`disp(pc)` for program memory, and `base[rN:b|w|d|q]` scaled index.
  Displacements (branches included) are relative to the instruction's first byte and take the
  shortest of the 1-, 2- and 4-byte encodings, settled across layout passes, so every branch
  reaches the whole 30-bit range; immediates are stored most significant byte first, data little
  endian. The access rules are errors (no immediate destination, no register as an address,
  `f` registers only for floating operands, a register pair below `r7`), as are out-of-range
  quick values, displacements, immediates, block lengths and field offsets. Directives: `org`,
  `db`/`.byte`, `dh`/`.word`, `dw`/`.long`, `name = expr`. `asm { }` errors name the C source
  line. The calling convention is the Series 32000 one: arguments pushed right to left, `jsr`,
  `enter [], n` / `exit []` / `ret 0` in the callee, `adjsp` in the caller to pop the arguments;
  Params sit at `8(fp)` upward, Locals below `fp`, and results come back in `r0` (`r1:r0` for
  `long long`). Comparisons become `cmpd` plus `Scond`; unsigned division is `deid` on a
  zero-extended pair; `long long` arithmetic uses `addcd`/`subcd`, `meid` and a bit-serial divide,
  with no helper calls. Globals use absolute mode. A linked image starts at the reset address
  `0`; the entry stub sets `sp` to `0x00100000`, calls `main()` and idles in a `wait` loop with
  the result in `r0`. Objects use the ad hoc COFF machine ID `0x3200` with four relocations: a
  little-endian data double word, a big-endian double-word immediate, and an absolute or
  PC-relative 4-byte displacement. There is no runtime library (no machine with documented I/O is
  modeled) and no boot loader or disk image; `examples/ns32k-freestanding/` builds a flat image.
  `tests/isa/ns32k.txt` lists every instruction and addressing mode with its encoding (checked by
  `tests/ns32k_assembler_test.cpp` under `make test`), `tests/ns32k/asm/` and
  `tests/ns32k/asm_errors/` (`tests/run_ns32k_asm_tests.sh`) check `asm { }` blocks,
  `tests/ns32k_link_test.py` checks every relocation in linked `coff`/`elf`/`aout` objects, and
  `tests/run_tests.sh --target=ns32k` / `tests/run_link_tests.sh --target=ns32k` compile the
  shared corpus plus `tests/ns32k/*.c`. No verified NS32000 emulator exists for this project
  (neither qemu nor open-simh models the Series 32000), so those suites are compile-and-link only
  and execution is unverified - see `docs/known-bugs.md`.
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
  arithmetic exactly like `R0`-`R7`, with no separate `GSP`/`SSP` opcode. This backend looks
  like every other small-register-file target here rather than a stack-machine port: a
  register holds one live value at a time, and a *separate*, backend-owned software
  stack - synthesized from `LD`/`ST` through a register this backend maintains as its
  own stack pointer - is the real spill area for anything beyond what its handful of
  named registers (see `VexCodegen.h`'s own class comment for the exact convention) can
  hold live at once. `PSH`/`POP`/`IRET`/`HLT` are real instructions (`VexAssembler.h`),
  available from an `asm { }` block for a hand-written interrupt handler/scheduler, but
  ordinary C codegen never emits them itself: spilling expressions or call frames through
  the one return stack instead of this backend's own unbounded one would risk the
  unbalanced-push hazard that stack's sharing brings, for no benefit. The `_ion()`/`_iof()`
  intrinsics compile to `SEI`/`CLI`. Every function,
  recursive or not, gets a uniform
  frame-pointer/stack-pointer-relative stack frame, reusing
  `IRBuilder`'s generic `Slot::frameOffset` the same way `M6809Codegen.cpp` does, so a
  recursive function can have an array Local or take `&` of one. `char`/`short`/`int`/`long` are all one 32-bit cell (the machine has no
  narrower `LD`/`ST`); an explicit or implicit narrowing conversion still masks and
  sign-extends correctly, but a bare `char`/`short` variable's own storage never
  silently wraps on overflow the same way real 8-/16-bit storage would. `long long` and
  `struct` aren't supported (see `VexCodegen.h`'s own class comment for the former's
  reason - no carry/overflow flag at all).
  `DIV` is unsigned-only and there's no shift instruction, so signed `/`/`%` and a
  variable-count `<<`/`>>` go through small shared runtime routines (software long
  division's sign-then-magnitude trick, and repeated doubling/halving) emitted once per
  program, or once in every object-mode link's entry object. `--format=raw` is a flat
  ROM a vendored reference interpreter (`tests/sim/vex/vex.c`) loads at `0x0100` and
  runs for real; `--format=coff`/`--link` support real separate compilation
  (`src/rt/vex/` is a real runtime library covering the whole machine: console output to
  stdout/stderr and input with an end-of-input test through the reference devices, `vex_exit()`,
  raw `vex_in()`/`vex_out()` for any port, `vex_sei()`/`vex_cli()`/`vex_hlt()`, and
  `vex_set_irq_handler()`/`vex_set_nmi_handler()`, which install a register-saving trampoline
  below `0x0100` so an ordinary C function can serve as an interrupt handler;
  `tests/run_vex_rt_tests.sh` runs all of it under the reference interpreter). `main`'s return value is left untouched in `R0` at the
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

- **esp8266** — Xtensa LX106 assembly (`Esp8266Assembler.h`), the ESP8266's own CPU core: a
  non-windowed Xtensa configuration (`XCHAL_CORE_ID "lx106"`, `XCHAL_HAVE_WINDOWED` = 0 in the
  real `core-isa.h` Espressif ships for it), so there's no `ENTRY`/`CALL4`/`CALL8`/`CALL12`/
  `RETW` at all - every call goes through `call0`/`callx0`/`ret` (the "call0 ABI" real Xtensa
  toolchains use for this exact reason). Confirmed present from the same source (`core-isa.h`/
  `xtensa-config.h`) and cross-checked against the opcode tables (`xtensa-modules.c`) of three
  independent sources (Espressif's own ESP8266 binutils overlay, upstream binutils, and QEMU's
  `dc233c` config) with zero mismatches on every opcode they share: code density (16-bit narrow
  instructions), 32-bit and 16-bit hardware multiply (`mull`/`mul16u`/`mul16s` - but no hardware
  divide at all), `l32r`, `nsa`/`nsau`, and the `ccount` cycle-counter special register. Confirmed
  *absent*: register windowing, the Loop option (`loop`/`loopnez`/`loopgtz`), the Boolean option,
  MAC16, DIV32 (`quos`/`quou`/`rems`/`remu`), MIN/MAX, SEXT, and floating point. Two items from
  the same source material are unconfirmed rather than guessed at - see `docs/known-bugs.md`.

  The assembler implements every instruction the lx106 config's own opcode table defines: the
  full base RRR ALU group (`add`/`addx2`/`addx4`/`addx8`/`sub`/`subx2`/`subx4`/`subx8`/`and`/
  `or`/`xor`/`neg`/`abs`/`moveqz`/`movnez`/`movltz`/`movgez`/`ssr`/`ssl`/`ssa8b`/`ssa8l`/`ssai`/
  `nsa`/`nsau`/`src`/`srl`/`sll`/`sra`/`slli`/`srai`/`srli`/`extui`), `mull`/`mul16u`/`mul16s`,
  every load/store (`l8ui`/`l16ui`/`l16si`/`l32i`/`s8i`/`s16i`/`s32i` plus the 16-bit density
  `l32i.n`/`s32i.n`), every branch (register-compare, zero-compare, immediate-compare with the
  real `b4const`/`b4constu` tables, and the bit-test `bbc`/`bbci`/`bbs`/`bbsi`), `j`/`call0`/
  `callx0`/`jx`/`ret`, `l32r`, `movi`/`addi`/`addmi`, `rsr`/`wsr`/`xsr` plus the confirmed special
  registers, the sync/system group (`isync`/`rsync`/`esync`/`dsync`/`excw`/`memw`/`extw`/`nop`/
  `break`/`syscall`/`simcall`/`rfe`/`rfde`/`rfi`/`rsil`/`waiti`/`ill`), and the rest of the 16-bit
  density set (`add.n`/`addi.n`/`mov.n`/`movi.n`/`beqz.n`/`bnez.n`/`ret.n`/`break.n`/`nop.n`/
  `ill.n`). Every branch's own displacement is relative to its own PC+4 regardless of whether
  the instruction itself is 2 or 3 bytes; register-compare/immediate-compare/bit-test branches
  have an 8-bit signed range, zero-compare branches 12-bit signed, `beqz.n`/`bnez.n` an unsigned,
  *forward-only* 0-63 range, and `j`/`call0` an 18-bit signed range (`call0`'s own target must
  also be 4-byte aligned). `tests/esp8266_assembler_test.cpp` checks every one of these against
  bytes independently rebuilt from the same field-position/opcode-constant tables (no Xtensa
  toolchain is available locally to cross-assemble against - see docs/known-bugs.md).

  `int`/`long` are 32 bits; there's no hardware divide at all (confirmed absent), so `/`/`%`
  (32- and 64-bit) are a bit-serial software restoring-division loop (`Esp8266Codegen.cpp`'s
  `divModCoreOnStack()`), and a 64-bit `*` is a 64-iteration software shift-and-add loop (no
  MAC16 either). Xtensa itself has no SLT-style compare-to-register instruction, so every
  comparison synthesizes its 0/1 result through a short conditional branch over an unconditional
  `j` (the same "safe branch" shape `M6502Codegen.h` uses, for the same reason: every Xtensa
  conditional branch's own displacement range is far smaller than `j`'s). There's also no
  hardware zero register (unlike RISC-V/MIPS) and no immediate-form bitwise instruction at all
  (`and`/`or`/`xor` are register-only) - `mov` is the real Xtensa assembler's own `or rd,rs,rs`
  idiom, and `~x` loads -1 into a scratch register first. Calls use `call0`/`callx0` (register-
  indirect), arguments pushed on the stack caller-cleanup style (the same deliberate
  simplification `Riscv32Codegen.h`/`MipsCodegen.h`/`SparcCodegen.h` make rather than Xtensa's
  own call0 argument-register convention); `a1` is the software stack-pointer convention (Xtensa
  has no hardware SP), `a0` the hardware link register `call0`/`callx0` set and `ret` reads.
  Xtensa has no `lui`-style wide-immediate instruction, so a 32-bit constant or label address
  outside `movi`'s own 12-bit range loads through `l32r` from a literal pool
  (`Esp8266Codegen.cpp`'s `litPool_`) placed before the code that reads it (`l32r` is backward-
  only), with a leading `j` over that pool keeping `--format=raw`'s own "enters at byte 0"
  convention true regardless. Every function entry (and the pool's own start) is `align 4`-
  padded, since `call0`'s target must be 4-byte-aligned despite every instruction here being 2
  or 3 bytes.

  Globals live in DRAM (`0x3FFE8000`, 80KB - `eagle.app.v6.ld`'s own `dram0_0_seg`), reserved
  with `ram n` after `ramorg`, the same flash/RAM split `stm32` uses; code, the literal pool and
  a flash-resident copy of each initialized global's own bytes live in IRAM (`0x40100000`, 32KB -
  the same linker script's `iram1_0_seg`) - there's no real SPI-flash-cache-mapped execution or
  SDK bootstrap modeled here at all (see this target's own scope note in `docs/known-bugs.md`).
  The entry sequence zeroes every global's own DRAM reservation, then (single-file compiles only
  - see `docs/known-bugs.md` for the `--link` gap) copies each nonzero initializer's bytes in
  from its flash template, before calling `main`; it halts in a `halt: j halt` self-loop with
  `main`'s result in `a2`.

  `--format=esp8266img` is esptool.py's own real ESP8266 firmware image layout (magic byte,
  flash-mode/size/frequency byte, entry point, one or more load-address/length/data segments,
  then a checksum byte) - a legitimate native executable container the real ROM bootloader
  reads, not a disk/boot image; `Esp8266ImageFormatWriter` always writes exactly one segment
  (this linked program's own IRAM image). `tests/esp8266image_format_test.cpp` checks the
  header/segment/checksum encoding byte-exact, the writer's size boundaries, a writer→reader
  round trip, a hand-built image (from the format's own documented spec) reading back correctly,
  and the reader rejecting a truncated file, a bad magic byte, a bad checksum and truncated
  segment data.

  The runtime library (`src/rt/esp8266/esp8266.h`) covers UART0 console I/O and GPIO - the two
  peripherals with a reliably, publicly documented register map - through plain C pointer
  dereferences to their fixed register addresses, the same convention `src/rt/coco/` uses; no
  SDK, no Wi-Fi, no RTOS (all out of scope - see that header's own comment and
  `docs/known-bugs.md`). `examples/esp8266` is a freestanding hello-world linked as
  `--platform=esp8266-esp8266img`. No verified Xtensa-LX106 emulator exists for this project
  (QEMU's own `xtensa` target ships only the windowed `dc232b`/`de212` configs - see
  `docs/known-bugs.md`), so `tests/run_tests.sh --target=esp8266` and the example's own `test`
  target are compile-(and-link-)only; the codegen's own run-time correctness was instead checked
  with a throwaway, non-shipped interpreter against the shared corpus's `// EXPECT:` values (see
  `docs/known-bugs.md` - not a substitute for a real emulator).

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
`z80-coleco`/`z80-gamegear`/`z80-sms`, plus `__COLECO__`/`__GAMEGEAR__`/`__SMS__`), `__SM83__`
(for `sm83-gameboy`, plus `__GAMEBOY__`), `__6809__`, `__8008__`, `__STM8__`,
`__STM32__`, `__I386__`, `__M16C__` (also for `m30626fjpfp`, plus
`__M30626FJPFP__`), `__PIC16__`, `__PIC18__`, `__R10000__` (also for
`r4000`, plus `__R4000__`), `__riscv` (also `__riscv32__`/`__riscv64__`, for `riscv32`/`riscv64`
respectively), `__CORTEX_M3__` (also for `cortex-m4`/
`cortex-m7`, plus `__CORTEX_M4__`/`__CORTEX_M7__`), `__MCS51__` (also for
`8051`/`8052`/`8031`/`8032`, plus each one's own `__8051__`/`__8052__`/
`__8031__`/`__8032__`), `__ARMV7A__`, `__ARMV8A__` (also `__aarch64__`),
`__POWERPC__` (also `__ppc__`), `__SPARC__` (also `__sparc__`), `__VAX__`
(also `__vax__`, for every VAX alias listed under `vax-KA780` above, plus
each one's own uppercased name as its own macro - `__VAX_KA780__`,
`__VAX8650__`, `__MICROVAX3900__`, `__VAXSTATION4000__`, `__RTVAX300__`,
etc.),
`__AVR__` (also `__AVR_ATmega328P__`), `__ALPHA__`
(also `__alpha__`), `__SATURN__`, `__TMS320C6713__` (also
`__tms320c6713__`), `__PARROTVM__`, `__VEX__`, `__MOARVM__`, `__ESP8266__` (also
`__esp8266__`) — see `src/main.cpp`'s
`predefinedMacros` setup in `main()`.
