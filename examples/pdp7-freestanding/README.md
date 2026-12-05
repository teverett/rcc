# pdp7-freestanding

Same `main.c` as the other `-freestanding` examples, compiled and linked as a freestanding
(bare-metal) binary for the `pdp7` target, producing a RIM-format paper-tape image `main.rim` with
no OS or C library.

- `make` runs the two-step compile-then-link pipeline, both steps as `--platform=pdp7-rim` (the
  compile step defaults to `coff` since `--link` isn't given yet - see `docs/using.md`'s
  `--platform` entry). Unlike the byte-addressable `-raw` targets, `pdp7-rim` packs real 18-bit
  PDP-7 words (see `src/fileformat/Pdp7TapePacking.h`) instead of plain bytes - there's no
  `pdp7-raw` platform.
- `make test` runs `main.rim` under a real `open-simh` PDP-7 simulator (`test.py`): the tape is
  deposited at octal 10000 (the linker's own load address) via the simulator's `load <file> <addr>`
  command, run to its `hlt`, and `main()`'s return value is read back out of the accumulator
  (`AC`). Requires `open-simh`'s `pdp7` on PATH.
