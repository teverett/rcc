# z80-ace

A "hello world" for the Jupiter Ace, compiled and linked against
`src/rt/ace/` (see that directory's own `ace.h`/`ace.c`): clears the
32x24 character-cell display file and prints `HELLO, WORLD!` straight
into it - plain memory-mapped stores at `$2400`, no `asm{}`/port I/O
needed for either operation.

Modeled on `../z80-sol20/Makefile` rather than `../z80-zx81/Makefile`:
the Ace's display is a proper memory-mapped character-cell screen (like
the Sol-20's Display RAM), not a ROM-driven, precisely-timed display
loop with no CPU-writable framebuffer at all (the ZX81's own situation -
see `../../src/rt/zx81/zx81.h`'s own header comment), so there's a real
video primitive to demonstrate the same way `z80-sol20` does.

## Building

```
make                # produces build/main.ace
```

`make` runs the two-file pipeline: `main.c` compiles on its own
(`--platform=z80-ace`, which assumes `coff` since no `--link` is given
yet - see `docs/using.md`'s own `--platform` entry), `src/rt/ace/ace.lib`
is built (or reused) via that directory's own Makefile, then the two
combine via `--link --platform=z80-ace` into `build/main.ace` - the real
Jupiter Ace cassette "bytes file" layout (see
`../../src/fileformat/ace/AceFormat.h`'s own header comment), loaded/
entered at `$8000` the same way `z80-sol20`'s own `--format=raw` image
is, just wrapped in the Ace's own two-chunk tape framing instead of
written bare.

## Testing

There is no verified Jupiter Ace emulator wired into this project (see
`docs/known-bugs.md`'s own entry) - MAME's own `ace` driver and the
standalone Ace emulators found while researching this platform have no
confirmed scriptable/headless mode this project could drive from a test
script, unlike `z80-python`'s own in-process API. `test.py` instead
decodes `build/main.ace` itself (an independent, from-spec parser,
checking both chunks' own length prefixes and XOR checksums, the same
"small from-spec parser, not rcc's own reader" approach
`examples/8080-mod80/test.py` takes with its own Intel HEX file), loads
the decoded program at its own header-declared start address, and runs
it on a real, independent Z80 core (`z80-python`) - checking that
Display RAM reads back `HELLO, WORLD!` followed by spaces once the
program halts.
