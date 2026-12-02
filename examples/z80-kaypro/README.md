# z80-kaypro

A "Hello, world" for the Kaypro II, a Z80/CP/M 2.2 portable computer, using
`src/rt/kaypro/`'s BDOS console-output wrapper.

Build with:

```
make
```

This produces `build/main.com`, a plain CP/M `.com` program with no header (see
`src/linker/factory/Z80LinkerFactory.cpp`'s `makeZ80KayproLinker()`) - copy it to a CP/M disk
image or a real Kaypro II's disk and run it by typing `main` at the CCP prompt.

`make test` runs it on an independent Z80 core (`z80-python`), with a minimal BDOS stand-in for
the two console-output calls this example reaches - see `test.py`'s own header comment.
