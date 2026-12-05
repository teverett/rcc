# pascal-vex

The Pascal-frontend analog of `../basic-vex/main.bas` (parsed by
`src/frontend/pascal/PascalFrontend.cpp` - see `docs/pascal-language.md`), running on Vex (a
9-register, 32-bit register machine): sums 1 to 10 with a `for` loop, doubles the result through a
`var` parameter (`DoubleIt`), and `writeln`s both along the way via `src/rt/vex/pascal_vex.c`'s
implementation of `write`/`writeln`, built on `src/rt/vex/vex.c`'s console-device wrappers.

- `make` runs the same object-then-link pipeline as `../basic-vex/`, with `main.pas` instead of
  `main.bas` and `pascal_vex.lib` instead of `basic_vex.lib`: `main.pas` compiles on its own
  (`--target=vex --format=coff`), `src/rt/vex/vex.lib` and `pascal_vex.lib` are built (or reused),
  then all three link with `--platform=vex-raw` into `build/main.raw`.
- `make test` builds the reference interpreter vendored at `tests/sim/vex/vex.c` and runs
  `build/main.raw` under it, checking it printed exactly the expected banner/sum/doubled-sum
  sequence.
- `DoubleIt`'s `var x: integer` parameter lowers onto an ordinary pointer parameter, with every
  read/write inside `DoubleIt` auto-dereferenced at its use sites - no new AST/IR primitive needed.
