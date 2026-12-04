# Building

```
make                # uses Homebrew's antlr4-cpp-runtime
make test           # the preprocessor/archive/Mach-O/hosted-linker/pic16+pic18 unit
                     # tests, then tests/run_tests.sh against every target that has one
```

`make test`'s own `test` target (see the Makefile for the live, authoritative
list - it is long and changes as targets are added) runs `tests/run_tests.sh`
against a subset of targets directly, plus dozens of per-platform/per-runtime
scripts (`tests/run_apple2_*`, `tests/run_vic20_*`, `tests/run_c64_*`,
`tests/run_coleco_rt_tests.sh`, `tests/run_altair_rt_tests.sh`, etc. - each
one's own tool, where it needs a separate one, is documented in
`docs/platforms.md`'s own per-target entry - a missing tool fails loudly
rather than being silently skipped).

Not every target `tests/run_tests.sh` can check is wired into `make test`;
invoke any of these directly with `tests/run_tests.sh build/bin/rcc
--target=<name>`. A target that's a deliberate, software-identical alias of
a sibling target (`8088`→`8086`, `r4000`→`r10000`, `cortex-m4`/`cortex-m7`/
`cortex-m33`→`cortex-m3`, every VAX model name→`vax-KA780` - see
`docs/platforms.md`) isn't separately runnable here - same backend, provably
byte-identical output.

The generated C++ lexer/parser code (`src/generated/`, from
`grammar/*.g4`) is checked into git - `make` never invokes the real
ANTLR tool itself, so building rcc needs only the ANTLR4 C++
*runtime* (headers/lib), not Java or the ANTLR jar. See the
Makefile's own header comment for how to point it at a non-Homebrew
runtime install instead.

After editing a `grammar/*.g4` file, regenerate `src/generated/` by
hand with `scripts/generate-grammars.sh` (or `make generate`, which
just runs that script), review the diff, and commit both together.
