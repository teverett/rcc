# i386-pcbios

A "hello world" that boots itself directly on a real/emulated PC - no DOS, no OS.
`build/main.img` is a real 1.44MB bootable floppy image: track 0, head 0, sector 1 holds
hand-written 16-bit boot code (`src/bootloader/i386pcbios/PcBiosBootSector.cpp`) that the BIOS
loads and runs automatically on power-up. That code reads the rest of the program off the disk
via `INT 13h`, switches the CPU into 32-bit flat protected mode with a minimal GDT, and jumps
straight into `main()` - see that file's own header comment for exactly why segments are
reloaded *before* the jump rather than after, and `docs/platforms.md`'s **i386-pcbios** entry for
the full design.

Once in protected mode, real-mode BIOS calls (`INT 10h`/`13h`/`16h`) are no longer reachable, so
`main.c` doesn't use `src/rt/pcbios/` (that library is for 16-bit real-mode targets like
`8086-dos`) - it links `src/rt/pcboot/` (`pcboot.h`/`pcboot.c`) instead, this target's own
runtime library, which writes straight to the VGA text-mode buffer's physical address `0xB8000`,
the same way every minimal "hello world" OS does: each character cell is 2 bytes (ASCII code,
then an attribute byte), and the BIOS already leaves the card in 80x25 text mode from POST, so no
mode-setting is needed. See `pcboot.h`'s own header comment for the full API and its limits (no
real hardware cursor, no scrolling).

`make` runs the three-file pipeline: `main.c` compiles on its own (`--target=i386-pcbios
--format=coff`), `src/rt/pcboot/pcboot.lib` is built (or reused) via that directory's own
Makefile, then the two combine via `--link --target=i386-pcbios --format=img --base=0x7e00` into
`build/main.img`. `--base=0x7e00` matches the boot sector's own default load address (right after
itself: `0x7c00` boot sector + 512 bytes = `0x7e00`) - the program is loaded directly where it
will run, with no relocation copy.

## Running it in an emulator

`./run.sh` builds `build/main.img` if needed and boots it interactively under
`qemu-system-i386` with a real display, so you can actually watch it boot - real BIOS POST,
then `hello` at the top-left of the screen. Close the qemu window (or `Ctrl-C` the script) to
stop it.

`make test` boots `build/main.img` for real under `qemu-system-i386`'s own BIOS emulation, from
a cold reset - not a bare-metal loader shortcut (unlike `tests/qemu_8086_run.py`'s `bare`/`dos`
modes, which inject a binary directly into guest memory and skip BIOS entirely). It connects to
qemu's gdb stub, lets real BIOS POST run, sets a breakpoint on the entry stub's own `hlt`, and
once execution gets there confirms `CS=0x0008` (proof the protected-mode switch actually
happened) and that the VGA text buffer at `0xB8000` holds `"hello"`. This is a materially
stronger check than a byte-layout test: it is the actual CPU, running the actual boot sector,
through the actual BIOS.

To see it for real in any other PC emulator (or on real hardware via a USB floppy emulator):

1. `make` to produce `build/main.img`.
2. Boot it in [QEMU](https://www.qemu.org/) (`qemu-system-i386 -fda build/main.img`), VirtualBox
   (attach it as a floppy image), Bochs, or any other PC emulator that boots a floppy image
   directly - `main.img`'s bytes are already a standard 1.44MB floppy layout, so no conversion is
   needed.
3. The screen clears to whatever the BIOS left on it, and `hello` appears at the top-left corner
   in light grey, then the machine halts.
