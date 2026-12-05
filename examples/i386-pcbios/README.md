# i386-pcbios

A "hello world" that boots itself directly on a real/emulated PC - no DOS, no OS.

- `build/main.img` is a 1.44MB bootable floppy image. Track 0/head 0/sector 1 holds a hand-written
  16-bit boot sector (`src/bootloader/i386pcbios/PcBiosBootSector.cpp`) that the BIOS loads and
  runs on power-up. It reads the rest of the program off disk via `INT 13h`, switches to 32-bit
  flat protected mode with a minimal GDT, and jumps into `main()`. See
  `docs/platforms.md`'s **i386-pcbios** entry for the full design.
- Once in protected mode, real-mode BIOS calls (`INT 10h`/`13h`/`16h`) are unreachable, so
  `main.c` links `src/rt/pcboot/` (not `src/rt/pcbios/`, which is for 16-bit real-mode targets
  like `8086-dos`). `pcboot` writes directly to the VGA text buffer at `0xB8000` (2 bytes per
  character cell: ASCII code, then attribute byte); the BIOS already leaves the card in 80x25 text
  mode from POST, so no mode-setting is needed. See `pcboot.h` for the API and its limits (no
  hardware cursor, no scrolling).
- `make` compiles `main.c` (`--target=i386-pcbios --format=coff`), builds/reuses
  `src/rt/pcboot/pcboot.lib`, then links with `--format=img --base=0x7e00` into `build/main.img`.
  `0x7e00` is the boot sector's own default load address (`0x7c00` + 512-byte boot sector), so the
  program loads directly where it runs, with no relocation copy.

## Running it in an emulator

- `./run.sh` builds `build/main.img` if needed and boots it interactively under
  `qemu-system-i386` with a display. Close the qemu window (or `Ctrl-C` the script) to stop it.
- `make test` boots `build/main.img` under `qemu-system-i386`'s BIOS emulation from a cold reset
  (unlike `tests/qemu_8086_run.py`'s `bare`/`dos` modes, which inject a binary directly into guest
  memory and skip BIOS). It connects to qemu's gdb stub, lets BIOS POST run, breaks on the entry
  stub's `hlt`, and confirms `CS=0x0008` (protected-mode switch happened) and that the VGA text
  buffer at `0xB8000` holds `"hello"`.
- To boot it anywhere else: `make` to produce `build/main.img`, then boot it in
  [QEMU](https://www.qemu.org/) (`qemu-system-i386 -fda build/main.img`), VirtualBox (attach as a
  floppy image), Bochs, or on real hardware via a USB floppy emulator - the image is already a
  standard 1.44MB floppy layout.
