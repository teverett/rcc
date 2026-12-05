#ifndef RCC_RT_AMIGA_H
#define RCC_RT_AMIGA_H

// Console output for `--target=68000-amiga`, through exec.library/dos.library's own fixed LVO
// (library vector offset) jump tables - the only part of AmigaOS's API surface this library
// covers (see docs/known-bugs.md's own entry on why: unlike a single ROM/BIOS call table on an
// 8-bit machine, AmigaOS's API spans dozens of libraries and hundreds of version-dependent
// functions, with no single bounded "whole" to implement completely the way e.g. the C64's
// KERNAL has).
//
// ExecBase (exec.library's own base pointer) lives at the fixed absolute address 4, set up by
// Kickstart before any program ever runs (Amiga ROM Kernel Reference Manual: Libraries,
// "Accessing Exec's Functions") - the same kind of always-mapped fixed address src/rt/sun2/
// sun2.c reads the PROM monitor's own jump table through, except here it's one pointer to
// chase rather than a whole vector table at address 0.
//
// Every library call here follows AmigaOS's own calling convention, not a C one: A6 holds the
// target library's base, arguments go in the specific D/A registers that library's own
// documentation assigns them (never on the stack), and the call itself is `jsr <LVO>(a6)`,
// `LVO` being that function's small negative offset into the library's jump table - amiga_arg0_/
// amiga_arg1_/amiga_arg2_/amiga_ret_ are the named globals (see M68kCodegen.h's label()) the
// asm blocks below move those register values through, the same pattern sun2.c's own asm
// blocks use.
//
// amiga_open_dos()/amiga_close_dos() must bracket every amiga_putchar()/amiga_puts() call: a
// program gets no library already open for it (unlike `Output()`'s own filehandle, which is
// always valid for a CLI/Workbench process without opening anything - only dos.library's own
// base needs opening here).
int amiga_open_dos(void);
void amiga_close_dos(void);

// Writes `c` to the process's current output stream (CLI window, or the console AmigaDOS's
// Shell/Run-Command gave this process). Returns `c`, matching the standard C putchar()
// convention, not the raw byte count dos.library's own Write() returns.
int amiga_putchar(int c);
// Writes the NUL-terminated string `s`, with no implied trailing newline.
void amiga_puts(const char *s);

#endif
