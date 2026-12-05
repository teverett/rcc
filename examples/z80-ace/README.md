# z80-ace

A "hello world" for the Jupiter Ace, compiled and linked against `src/rt/ace/` (see that
directory's `ace.h`/`ace.c`): clears the 32x24 character-cell display file and prints
`HELLO, WORLD!` straight into it - plain memory-mapped stores at `$2400`, no `asm{}`/port I/O
needed for either operation.

```
make                # produces build/main.ace
```

`make` compiles `main.c` on its own (`--platform=z80-ace`, which defaults to `coff` since
`--link` isn't given yet - see `docs/using.md`'s `--platform` entry), builds (or reuses)
`src/rt/ace/ace.lib`, then links with `--platform=z80-ace` into `build/main.ace` - the real
Jupiter Ace cassette "bytes file" layout (see `../../src/fileformat/ace/AceFormat.h`), loaded and
entered at `$8000`, wrapped in the Ace's own two-chunk tape framing.

## Testing

No verified Jupiter Ace emulator is wired into this project (see `docs/known-bugs.md`).
`test.py` instead decodes `build/main.ace` itself with an independent, from-spec parser (checking
both chunks' length prefixes and XOR checksums), loads the decoded program at its
header-declared start address, and runs it on a real, independent Z80 core (`z80-python`) -
checking that Display RAM reads back `HELLO, WORLD!` followed by spaces once the program halts.
