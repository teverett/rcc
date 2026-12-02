# z80-einstein

A "Hello, world" for the Tatung Einstein TC-01, a Z80/Xtal DOS (CP/M-compatible) British home
computer, using `src/rt/einstein/`'s BDOS console-output wrapper.

Build with:

```
make
```

This produces `build/main.com`, a plain CP/M `.com` program with no header (see
`src/linker/factory/Z80LinkerFactory.cpp`'s `makeZ80EinsteinLinker()`) - copy it to an Einstein
disk image and run it by typing `main` at the Xtal DOS prompt.

`make test` runs it on an independent Z80 core (`z80-python`), with a minimal BDOS stand-in for
the two console-output calls this example reaches - see `test.py`'s own header comment.
