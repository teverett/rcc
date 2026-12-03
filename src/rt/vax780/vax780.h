#ifndef RCC_RT_VAX780_H
#define RCC_RT_VAX780_H

// General-purpose runtime library for rcc's `vax-KA780` backend. Unlike every other target
// under src/rt/, the VAX backend models no OS, BIOS, or memory-mapped device (see
// docs/platforms.md's vax-KA780 entry) - a linked program starts at `_start` and runs until
// it halts, with nothing to call for console or disk I/O. This library is therefore almost
// entirely plain C, with no hardware dependency: the buffer/string primitives a C program
// otherwise has no way to get without a real libc. The one exception is vax780_halt(), a
// one-instruction `asm { }` block, since there's no C statement for `halt` - it lets a
// program stop the CPU from anywhere instead of only by returning from main().
//
// Include this file directly (`#include "vax780.c"`) for a single-file `--format=raw` build,
// or compile vax780.c on its own and `--link` it (`--format=coff`/`elf`/`aout`).

// Executes the `halt` instruction, stopping the CPU immediately. Never returns.
void vax780_halt();

// Sets the first `n` bytes of `dst` to `c` (truncated to a byte). Returns `dst`.
char *vax780_memset(char *dst, int c, int n);
// Copies `n` bytes from `src` to `dst`, which must not overlap. Returns `dst`.
char *vax780_memcpy(char *dst, char *src, int n);
// Copies `n` bytes from `src` to `dst`, correct even when the two ranges overlap. Returns `dst`.
char *vax780_memmove(char *dst, char *src, int n);
// Compares the first `n` bytes of `a` and `b` as unsigned bytes. Returns 0 if equal, else a
// negative or positive value with the sign of the first differing byte's `a[i] - b[i]`.
int vax780_memcmp(char *a, char *b, int n);

// The length of the NUL-terminated string `s`, not counting the NUL.
int vax780_strlen(char *s);
// Copies the NUL-terminated string `src`, including its NUL, into `dst`. Returns `dst`.
char *vax780_strcpy(char *dst, char *src);
// Copies at most `n` bytes of the NUL-terminated string `src` into `dst`, padding the rest
// of `dst` up to `n` bytes with NUL if `src` is shorter; does not NUL-terminate `dst` if
// `src` is `n` bytes or longer. Returns `dst`.
char *vax780_strncpy(char *dst, char *src, int n);
// Compares the NUL-terminated strings `a` and `b` as unsigned bytes. Returns 0 if equal, else
// a negative or positive value with the sign of the first differing byte's `a[i] - b[i]`.
int vax780_strcmp(char *a, char *b);
// Compares at most `n` bytes of the NUL-terminated strings `a` and `b`, stopping early at the
// first NUL in either. Same return convention as vax780_strcmp().
int vax780_strncmp(char *a, char *b, int n);

// The absolute value of `x` (`vax780_abs(-2147483648)` overflows back to itself, same as `-x`
// would).
int vax780_abs(int x);

// Writes `value`'s decimal representation (a leading `-` if negative) into `buf`, NUL-terminated,
// and returns the number of characters written before the NUL. `buf` must be at least 12 bytes.
int vax780_itoa(int value, char *buf);
// Writes `value`'s decimal representation (unsigned, so always non-negative) into `buf`,
// NUL-terminated, and returns the number of characters written before the NUL. `buf` must be
// at least 11 bytes.
int vax780_utoa(unsigned int value, char *buf);

#endif
