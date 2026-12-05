# examples

Small, buildable programs demonstrating `rcc` usage, each in its own
directory with a `Makefile` and a `README.md` of its own:

- `hosted-hello` — hosted executable for the current desktop OS (macOS/Linux/Windows)
- `m30626fjpfp-freestanding` — freestanding binary for the `m30626fjpfp` target
- `6502-freestanding` — freestanding binary for the `6502` target
- `6502-asm-input` — the same kind of freestanding binary, but built by compiling a checked-in
  `.s` file directly (no C source, no frontend) instead of `main.c`
- `basic-6502-dos33` — BASIC "hello world" for the Apple ][, linked as
  `--platform=6502-prodos` against `src/rt/apple2/`'s runtime
- `basic-vex` — the same BASIC program as `basic-6502-dos33`, running on `vex` instead
- `pascal-vex` — the Pascal-frontend analog of `basic-vex`, running on `vex`
- `68000-freestanding` — freestanding binary for the `68000` target
- `68010-sun2` — Sun-2 workstation "hello world" for `68010-sun2`, printing through the
  PROM monitor's `sunromvec` console calls; no verified emulator yet, so `test` only checks
  the link succeeds
- `68000-amiga` — Amiga "hello world" for `68000-amiga`, printing through `dos.library`'s
  `Write()` call; no usable emulator (no Amiga QEMU model, and a real one needs a
  non-distributable Kickstart ROM), so `test` only checks the link succeeds
- `ns32k-freestanding` — freestanding binary for the `ns32k` (NS32016/NS32032/NS32332/NS32532)
  target; no verified emulator, so `test` only checks the link and the image's entry sequence
- `pdp7-freestanding` — freestanding RIM-tape binary for the `pdp7` target
- `msp430x-freestanding` — freestanding flat binary for the `msp430x` target
- `6502-2a03` — NES "hello world" for `2a03`, linked as
  `--platform=2a03-nes --base='$8000'` into an iNES ROM image
- `6502-5200` — Atari 5200 "hello world" for `6502`, linked as
  `--link --target=5200 --format=a5200 --base='$8000'` against `src/rt/atari5200/`'s runtime
  library into a cartridge image
- `6502-atari2600` — Atari 2600 "hello world" for `atari2600`, linked as
  `--platform=atari2600-a26 --base='$F000'` into a cartridge image
- `6502-atari400` — Atari 400/800 "hello world" for `6502`, linked as
  `--platform=6502-atari` against `src/rt/atari400/`'s CIO-call runtime
  library
- `6502-oric` — Tangerine Oric-1/Oric Atmos "hello world" for `6502`, linked as
  `--platform=6502-raw` against `src/rt/oric/`'s memory-mapped text-screen runtime library
- `6502-bbc` — BBC Micro "hello world" for `6502`, linked as
  `--platform=6502-ssd` (a real Acorn DFS disc image) against
  `src/rt/bbc/`'s MOS-call runtime library
- `6502-c64` — Commodore 64 "hello world" for `6502`, linked as
  `--platform=6502-prg` against `src/rt/c64/`'s KERNAL-call runtime
  library
- `6502-dos33` — Apple ][ "hello world" for `6502`, linked as
  `--platform=6502-prodos` against `src/rt/apple2/`'s ROM-call runtime
  library
- `6502-a2boot` — Apple ][ self-booting "hello world" for `6502`, linked as
  `--platform=6502-a2boot` with no filesystem and no runtime library, calling
  the Monitor ROM directly from a hand-written boot sector
- `i386-pcbios` — PC BIOS self-booting "hello world" for `i386`, linked as
  `--platform=i386-pcbios-img` with no OS and no runtime library, switching
  into 32-bit protected mode from a hand-written boot sector and printing
  straight to VGA text memory
- `6502-vic20` — Commodore VIC-20 "hello world" for `6502`, linked as
  `--platform=6502-prg` against `src/rt/vic20/`'s KERNAL-call runtime
  library
- `8086-msdos` — MS-DOS "hello world" for `8086-dos`, linked as
  `--platform=8086-dos-raw` (a directly-runnable `.com`) against
  `src/rt/msdos/`'s `INT 21h` runtime library
- `8086-pcxt` — IBM 5160 (PC/XT)-class "hello world" for `8086-dos`, also linked as
  `--platform=8086-dos-raw` but against `src/rt/pcbios/`'s `INT 10h`/`INT 13h`/`INT 16h`
  BIOS-call runtime library instead (plus one `src/rt/msdos/` call to leave a completion
  marker `test.py` checks for)
- `i286-dos` — the same PC/XT-style "hello world" as `8086-pcxt`, compiled
  `--target=i286-dos` instead and linked against the exact same `src/rt/pcbios/`/
  `src/rt/msdos/` libraries (`i286-dos` shares `8086-dos`'s COFF machine ID and ABI, so
  neither library needs rebuilding), plus one `asm { pusha \n popa }` block proving a
  real 80286-only instruction compiles, links, and runs
- `z80-trs80` — TRS-80 "hello world" for `z80`, linked as
  `--platform=z80-cmd` against `src/rt/trs80/`'s video-RAM runtime
  library
- `z80-trs80m1boot` — self-booting TRS-80 Model I "hello world" for `z80`, linked as
  `--format=trs80m1boot` with no TRSDOS and no runtime library, reading itself off a real
  floppy via the memory-mapped WD1771 floppy disk controller from a hand-written boot sector
- `z80-trs80m3boot` — the same self-booting "hello world", linked as `--format=trs80m3boot`
  for the TRS-80 Model III instead, whose boot sector talks to its own port-mapped WD1793
  controller
- `z80-cpc` — Amstrad CPC "hello world" for `z80`, linked as `--platform=z80-raw`
  against `src/rt/cpc/`'s Gate-Array/screen-memory runtime library
- `z80-gamegear` — Sega Game Gear demo for `z80-gamegear`, linked as
  `--platform=z80-gamegear-gg` against `src/rt/gamegear/`'s Mode-4 VDP/sound runtime library
- `z80-sms` — Sega Master System demo for `z80-sms`, linked as
  `--platform=z80-sms-sms` against `src/rt/sms/`'s Mode-4 VDP/sound runtime library
- `z80-coleco` — ColecoVision "hello world" for `z80-coleco`, linked as
  `--platform=z80-coleco-colecorom` against `src/rt/coleco/`'s
  port-mapped VDP/controller/sound runtime library
- `z80-msx` — MSX "hello world" for `z80-msx`, linked as
  `--platform=z80-msx-msxrom` against `src/rt/msx/`'s MSX BIOS `CALL`
  runtime library
- `z80-msx2` — MSX2 "hello world" for `z80-msx2`, linked as
  `--platform=z80-msx2-msxrom` (the same cartridge convention as
  `z80-msx`) against `src/rt/msx2/`'s runtime library - every MSX1
  primitive plus a handful of MSX2-only SUB-ROM calls (palette/VDP
  status/extended screen modes) reached through EXTROM
- `8080-altair` — MITS Altair 8800 "hello world" for `8080`, linked as
  `--platform=8080-raw` against `src/rt/altair/`'s port-mapped 88-2SIO
  serial runtime library
- `8080-imsai` — IMSAI 8080 "hello world" for `8080`, linked as
  `--platform=8080-raw` against `src/rt/imsai/`'s port-mapped SIO-2
  serial runtime library
- `8080-h8` — Heathkit H8 "hello world" for `8080`, linked as
  `--platform=8080-raw` against `src/rt/h8/`'s port-mapped console UART
  runtime library
- `8080-mod80` — Intel Intellec 8/MOD 80 "hello world" for `8080`, linked
  as `--platform=8080-hex` (the machine's own native tape-load format)
  against `src/rt/mod80/`'s port-mapped console UART runtime library
- `z80-sol20` — Processor Technology Sol-20 "hello world" for `z80`, linked as
  `--platform=z80-raw` against `src/rt/sol20/`'s port-mapped SDI serial
  runtime library
- `z80-h89` — Heath/Zenith H89 "hello world" for `z80`, linked as
  `--platform=z80-raw` against `src/rt/h89/`'s port-mapped console UART
  runtime library
- `z80-kaypro` — Kaypro II "hello world" for `z80-kaypro`, linked as
  `--platform=z80-kaypro-raw` (a CP/M `.com` program) against
  `src/rt/kaypro/`'s BDOS-call runtime library
- `z80-sordm5` — Sord M5 cartridge for `z80-sordm5`, linked as
  `--platform=z80-sordm5-raw` against `src/rt/sordm5/`'s port-mapped
  VDP/sound/keyboard runtime library
- `z80-mtx` — Memotech MTX "hello world" for `z80-mtx`, linked as
  `--platform=z80-mtx-raw` against `src/rt/mtx/`'s port-mapped
  VDP/sound/keyboard runtime library
- `z80-lynx` — Camputers Lynx "hello world" for `z80-lynx`, linked as
  `--platform=z80-lynx-raw` against `src/rt/lynx/`'s port-mapped
  CRTC/sound/keyboard runtime library
- `z80-einstein` — Tatung Einstein TC-01 "hello world" for `z80-einstein`, linked as
  `--platform=z80-einstein-raw` (a CP/M `.com` program) against
  `src/rt/einstein/`'s BDOS-call runtime library
- `z80-ace` — Jupiter Ace "hello world" for `z80`, linked as
  `--platform=z80-ace` (the machine's own native cassette "bytes file"
  format) against `src/rt/ace/`'s memory-mapped display/keyboard/speaker
  runtime library
- `z80-zx81` — ZX81 (16K) "hello world" for `z80-zx81`, linked as
  `--platform=z80-zx81-raw` (loaded at `$6000` and started with `USR`)
  against `src/rt/zx81/`'s display-file/keyboard runtime library
- `6809-coco` — TRS-80 Color Computer "hello world" for `6809`, linked as
  `--platform=6809-raw` against `src/rt/coco/`'s video-RAM runtime
  library
- `6809-dragon32` — Dragon 32 "hello world" for `6809`, linked as
  `--platform=6809-raw` against `src/rt/dragon32/`'s video-RAM runtime library
- `6809-dragon64` — Dragon 64 "hello world" for `6809`, linked as
  `--platform=6809-raw` against `src/rt/dragon64/`'s video-RAM runtime library
- `6809-vectrex` — GCE Vectrex cartridge for `6809-vectrex`, linked as
  `--platform=6809-vectrex-vectrex` against `src/rt/vectrex/`'s BIOS-call
  runtime library
- `cp1610-intv` — Mattel Intellivision "hello world" for `cp1610-intv`, linked as
  `--platform=cp1610-intv-intvbin` against `src/rt/intv/`'s STIC/PSG runtime library
- `tms9900-ti994a` — TI-99/4A "hello world" for `tms9900`, linked as `--format=raw`
  against `src/rt/ti994a/`'s TMS9918A VDP runtime library
- `z80-zxspectrum` — ZX Spectrum "hello world" for `z80`, linked as
  `--platform=z80-sna` against `src/rt/zxspectrum/`'s memory-mapped
  runtime library
- `cortex-m33-rp2350` — "hello world" for the RP2350 (Raspberry Pi Pico 2),
  linked as `--platform=cortex-m33-raw` (also builds `--platform=cortex-m33-uf2`,
  the real BOOTSEL-drive image) against `src/rt/rp2350/`'s SIO/UART0
  runtime library; no verified emulator is wired in, so `test` only
  confirms the build output exists
- `vex` — "hello world" for `vex`, linked as `--platform=vex-raw` against
  `src/rt/vex/`'s console-device runtime library; `test` builds and runs
  it under the real reference interpreter vendored at
  `tests/sim/vex/vex.c`
- `moarvm-hello` — "hello world" for `moarvm`, a single `rcc --target=moarvm`
  invocation straight to the final bytecode file (no link step, no runtime
  library - this backend is whole-program only, like `vex`); `test` runs it
  under the real `moar` interpreter (`brew install moarvm`)
- `sm83-gameboy` — Game Boy cartridge for `sm83-gameboy`, linked as
  `--platform=sm83-gameboy-gbrom` (the real cartridge ROM format, header
  and checksums included) against `src/rt/gameboy/`'s memory-mapped
  LCD/timer/sound/serial runtime library; `test` runs it under the real
  emulator PyBoy (`pip install pyboy`)
- `w65816-snes` — Super Nintendo/Super Famicom demo for `w65816`, linked as
  `--platform=w65816-snesrom` against `src/rt/snes/`'s PPU/DMA/joypad
  runtime library; no scriptable SNES emulator is available in this
  environment, so `test` only checks the ROM's structural validity
  (size, header, checksum, reset vector) rather than running it
- `sparc-ipx` — bare-metal demo for `sparc`, linked as `--format=raw` against
  `src/rt/ipx/`'s general-purpose runtime library (named after the Sun
  SPARCstation IPX; no OS, PROM, or hardware is modeled - see that library's
  own header comment); `test` runs it under `qemu-system-sparc -M none`
- `esp8266` — freestanding demo for `esp8266` (Xtensa LX106, call0 ABI), linked as
  `--format=esp8266img` against `src/rt/esp8266/`'s register-level UART/GPIO runtime library (no
  Wi-Fi, no SDK - see that library's own header comment); no usable Xtensa-LX106 emulator is
  available in this project, so `test` only checks the linked image is non-empty

`examples.mk` is shared `Makefile` plumbing (the `$(RCC)` binary path, picked
per host OS) included by each example's `Makefile`.
