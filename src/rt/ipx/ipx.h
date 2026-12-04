#ifndef RCC_RT_IPX_H
#define RCC_RT_IPX_H

// General-purpose runtime library for rcc's `sparc` backend, named after the Sun SPARCstation
// IPX (a sun4c-class SPARCstation built around this backend's V8 integer unit). Like
// vax-KA780 (see src/rt/vax780/), the sparc backend models no OS, PROM/OpenBoot, or
// memory-mapped device - a linked program starts at `_start` and runs until it halts, with
// nothing to call for console or disk I/O (qemu's `-M none` machine used to test this backend
// has no device at all, let alone the IPX's real SBus/Lance/SCSI/cgthree hardware). This
// library is therefore almost entirely plain C, with no hardware dependency: the buffer/string
// primitives a C program otherwise has no way to get without a real libc. The one exception is
// ipx_halt(), a self-branch `asm { }` loop, since SPARC has no single `halt` instruction - it
// lets a program stop the CPU from anywhere instead of only by returning from main().
//
// Include this file directly (`#include "ipx.c"`) for a single-file `--format=raw` build, or
// compile ipx.c on its own and `--link` it (`--format=coff`/`elf`/`aout`).

// Loops on itself forever (`halt: ba halt`), stopping the CPU from making further progress.
// Never returns.
void ipx_halt();

// Sets the first `n` bytes of `dst` to `c` (truncated to a byte). Returns `dst`.
char *ipx_memset(char *dst, int c, int n);
// Copies `n` bytes from `src` to `dst`, which must not overlap. Returns `dst`.
char *ipx_memcpy(char *dst, char *src, int n);
// Copies `n` bytes from `src` to `dst`, correct even when the two ranges overlap. Returns `dst`.
char *ipx_memmove(char *dst, char *src, int n);
// Compares the first `n` bytes of `a` and `b` as unsigned bytes. Returns 0 if equal, else a
// negative or positive value with the sign of the first differing byte's `a[i] - b[i]`.
int ipx_memcmp(char *a, char *b, int n);

// The length of the NUL-terminated string `s`, not counting the NUL.
int ipx_strlen(char *s);
// Copies the NUL-terminated string `src`, including its NUL, into `dst`. Returns `dst`.
char *ipx_strcpy(char *dst, char *src);
// Copies at most `n` bytes of the NUL-terminated string `src` into `dst`, padding the rest
// of `dst` up to `n` bytes with NUL if `src` is shorter; does not NUL-terminate `dst` if
// `src` is `n` bytes or longer. Returns `dst`.
char *ipx_strncpy(char *dst, char *src, int n);
// Compares the NUL-terminated strings `a` and `b` as unsigned bytes. Returns 0 if equal, else
// a negative or positive value with the sign of the first differing byte's `a[i] - b[i]`.
int ipx_strcmp(char *a, char *b);
// Compares at most `n` bytes of the NUL-terminated strings `a` and `b`, stopping early at the
// first NUL in either. Same return convention as ipx_strcmp().
int ipx_strncmp(char *a, char *b, int n);

// The absolute value of `x` (`ipx_abs(-2147483648)` overflows back to itself, same as `-x`
// would).
int ipx_abs(int x);

// Writes `value`'s decimal representation (a leading `-` if negative) into `buf`, NUL-terminated,
// and returns the number of characters written before the NUL. `buf` must be at least 12 bytes.
int ipx_itoa(int value, char *buf);
// Writes `value`'s decimal representation (unsigned, so always non-negative) into `buf`,
// NUL-terminated, and returns the number of characters written before the NUL. `buf` must be
// at least 11 bytes.
int ipx_utoa(unsigned int value, char *buf);

#endif
